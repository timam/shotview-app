#include "viewersession.h"
#include "imaging/cameras.h"
#include "map/regions.h"
#include "platform/fileversion.h"
#include "platform/motion.h"
#include "platform/trash.h"
#include "platform/reveal.h"
#include "platform/share.h"
#include <QClipboard>
#include <QMimeData>
#include <QTransform>
#include <QDir>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QRandomGenerator>
#include <QScopeGuard>
#include <QScreen>
#include <QtConcurrentRun>
#include <algorithm>
#ifdef Q_OS_MACOS
#include <dirent.h>
#include <mach/mach.h>
#elif defined(Q_OS_WIN)
#include <qt_windows.h>
#endif

namespace {
enum Role { Name = Qt::UserRole + 1, Thumbnail, Favorite, Pair };

int validIdleSeconds(int seconds)
{
    constexpr int choices[] = {1, 2, 3, 5, 10};
    return std::ranges::find(choices, seconds) != std::end(choices) ? seconds : 2;
}

int cacheBudgetKiB()
{
    quint64 available = 1024 * 1024 * 1024;
#ifdef Q_OS_MACOS
    vm_statistics64_data_t stats{};
    mach_msg_type_number_t length = HOST_VM_INFO64_COUNT;
    const auto host = mach_host_self();
    if (host_statistics64(host, HOST_VM_INFO64, reinterpret_cast<host_info64_t>(&stats),
                          &length) == KERN_SUCCESS)
        available = (quint64(stats.free_count) + stats.inactive_count) * vm_page_size;
    mach_port_deallocate(mach_task_self(), host);
#elif defined(Q_OS_WIN)
    MEMORYSTATUSEX stats{};
    stats.dwLength = sizeof(stats);
    if (GlobalMemoryStatusEx(&stats))
        available = stats.ullAvailPhys;
#endif
    return int(qBound<quint64>(16 * 1024, available / 8192, 256 * 1024));
}

QSize previewSize()
{
    int dimension = 2048;
    if (qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        for (const auto screen : QGuiApplication::screens()) {
            const auto size = screen->size();
            dimension = qMax(dimension, qRound(qMax(size.width(), size.height())
                                               * screen->devicePixelRatio()));
        }
    }
    return {dimension, dimension};
}

DecodedPhoto decodePreview(const Photo &photo, const QColorSpace &target)
{
    DecodedPhoto result;
    result.preview = true;
    // Fit the common 1620 x 1080 camera preview without decoding multi-megapixel JPEGs at full size.
    auto image = Imaging::rawPreview(photo.path, {1620, 1620}, &result.original);
    result.image = displayImage(std::move(image), target);
    return result;
}

DecodedPhoto decode(const Photo &photo, QSize bounds, const QColorSpace &target, bool hdr)
{
    DecodedPhoto result;
    // The digest reads the whole file, so it does that while the photo loads. Waiting for it runs a
    // job that no thread has taken yet on this one, so a busy pool can't block it for good. A photo
    // that fails to load doesn't wait for its digest.
    auto digest = QtConcurrent::run(fileDigest, photo.path);
    // Beside the camera's JPEG, the one inside the RAW would look the same.
    result.image = Imaging::load(photo.path, bounds, nullptr, &result.original, hdr, !photo.alternate.isEmpty());
    if (!result.image.isNull())
        result.digest = digest.result();
    else
        digest.cancel();
    if (!photo.version.isEmpty() && !photo.unchanged()) {
        result = {};
        result.changed = true;
        return result;
    }
    result.image = displayImage(std::move(result.image), target);
    return result;
}

struct About {
    Imaging::Details details;
    QString region;
    QVariantMap camera;
};

About about(const QString &path)
{
    const auto details = Imaging::details(path);
    const auto camera = Imaging::findCamera(details.make, details.model);
    const auto art = Imaging::cameraArt(camera.drawing.isEmpty() ? "generic" : camera.drawing);
    const auto lines = art.bounds.isNull() ? QStringList()
                                           : QStringList(art.lines.begin(), art.lines.end());
    // Zero and zero is no place.
    const auto region = details.place.isNull() ? Region() : regionAt(details.place);
    return {details, region.land.isEmpty() ? region.sea : region.land,
            {{"maker", camera.maker}, {"name", camera.name}, {"bounds", art.bounds}, {"lines", lines}}};
}
}

ViewerSession::ViewerSession()
{
    m_pool.setMaxThreadCount(2);
    m_previewPool.setMaxThreadCount(1);
    m_detailsPool.setMaxThreadCount(1);
    m_cache.setMaxCost(cacheBudgetKiB());
    m_settleTimer.setSingleShot(true);
    m_settleTimer.setInterval(140);
    connect(&m_settleTimer, &QTimer::timeout, this, [this] {
        startDecode(m_photos.at(m_index), m_zoomed);
    });
    m_timer.setInterval(1000 * qBound(1, m_settings.value("interval", 4).toInt(), 3600));
    m_sort = qBound(0, m_settings.value("order", 0).toInt(), 2);
    m_group = m_settings.value("group").toBool();
    m_rawFirst = m_settings.value("rawFirst").toBool();
    m_shuffle = m_settings.value("shuffle").toBool();
    m_loop = m_settings.value("loop", m_settings.value("repeat", false)).toBool();
    m_confirmTrash = m_settings.value("confirmTrash", true).toBool();
    m_reopenLastFolder = m_settings.value("reopenLastFolder", false).toBool();
    m_scrollChangesPhoto = m_settings.value("scrollChangesPhoto", false).toBool();
    m_dim = qBound(0, m_settings.value("dim", 86).toInt(), 100);
    m_hideControlsAfter = validIdleSeconds(m_settings.value("hideControlsAfter", 2).toInt());
    m_filmstripOnOpen = m_settings.value("filmstripOnOpen", true).toBool();
    m_maps = m_settings.value("maps", true).toBool();
    m_photoOpened = m_settings.value("photoOpened", false).toBool();
    connect(&m_timer, &QTimer::timeout, this, &ViewerSession::advance);
    connect(&m_animation, &Imaging::Animation::frameReady, this, &ViewerSession::showFrame);
}

int ViewerSession::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QHash<int, QByteArray> ViewerSession::roleNames() const
{
    return {{Name, "fileName"}, {Thumbnail, "thumbnail"}, {Favorite, "favorite"}, {Pair, "pair"}};
}

QVariant ViewerSession::data(const QModelIndex &item, int role) const
{
    if (!item.isValid() || item.row() >= count())
        return {};
    const auto &photo = m_photos.at(item.row());
    switch (role) {
    case Name: return QFileInfo(photo.path).fileName();
    case Thumbnail:
        return QString("image://thumbnails/%1/").arg(m_profile) + QString::fromLatin1(
            (photo.picture.isEmpty() ? photo.key() : photo.picture).toUtf8().toBase64(QByteArray::Base64UrlEncoding));
    case Favorite: return m_stars.paths.contains(photo.path);
    case Pair: return photo.pair();
    default: return {};
    }
}

QString ViewerSession::path() const
{
    return m_index < 0 ? QString() : m_photos.at(m_index).path;
}

QString ViewerSession::fileName() const { return QFileInfo(path()).fileName(); }
QString ViewerSession::thumbnailAt(int row) const { return data(createIndex(row, 0), Thumbnail).toString(); }
QString ViewerSession::folderName() const { return QFileInfo(m_folder).fileName(); }
bool ViewerSession::reducedMotion() const { return ::reducedMotion(); }
bool ViewerSession::canSave() const
{
    return rotation() && !m_source.isEmpty() && !m_busy && Imaging::canSave(path());
}

void ViewerSession::openUrl(const QUrl &url)
{
    if (url.isLocalFile())
        openPath(url.toLocalFile());
    else
        fail(tr("That isn’t a photo file"));
}

QStringList ViewerSession::recentFolders() const
{
    return m_settings.value("recentFolders").toStringList();
}

void ViewerSession::rememberFolder()
{
    auto folders = recentFolders();
    if (folders.value(0) == m_folder)
        return;
    folders.removeAll(m_folder);
    folders.prepend(m_folder);
    m_settings.setValue("recentFolders", folders.mid(0, 8));
    emit recentFoldersChanged();
}

void ViewerSession::openRecentFolder(const QString &folder)
{
    openFolder(QUrl::fromLocalFile(folder));
}

void ViewerSession::restoreLastFolder()
{
    if (!m_reopenLastFolder || !m_folder.isEmpty())
        return;
    m_folder = recentFolders().value(0);
    scan(true);
}

void ViewerSession::clearRecentFolders()
{
    m_settings.remove("recentFolders");
    emit recentFoldersChanged();
}

void ViewerSession::openFolder(const QUrl &url)
{
    if (!url.isLocalFile() || !QFileInfo(url.toLocalFile()).isDir())
        return fail(tr("Couldn’t open that folder"));
    m_timer.stop();
    emit viewerRequested();
    m_onlyStars = m_starsShown = false;
    m_folder = QDir(url.toLocalFile()).absolutePath();
    rememberFolder();
    resetAlbum({}, -1);
    scan();
}

void ViewerSession::openPath(const QString &file)
{
    const QFileInfo info(file);
    if (info.isDir())
        return openFolder(QUrl::fromLocalFile(file));
    if (file.isEmpty())
        return;
    if (!Imaging::extensions().contains(info.suffix().toLower()))
        return fail(tr("This file type isn’t supported"));
    m_timer.stop();
    emit viewerRequested();
    Photo photo(info.absoluteFilePath());
    const auto known = std::ranges::find(m_photos, photo.path, &Photo::path);
    if (!m_onlyStars && m_folder == info.absolutePath() && known != m_photos.end()) {
        // The filmstrip already shows this folder, so only the photo changes.
        photo.alternate = known->alternate;
        photo.picture = known->picture;
        const int row = int(known - m_photos.begin());
        auto photos = m_photos;
        photos[row] = photo;
        resetAlbum(std::move(photos), row);
    } else {
        m_onlyStars = m_starsShown = false;
        m_folder = info.absolutePath();
        m_folderPending = true;
        resetAlbum({photo}, 0);
    }
    if (info.isFile())
        rememberFolder();
    scan(false, photo.path);
}

void ViewerSession::resetAlbum(QList<Photo> photos, int target)
{
    beginResetModel();
    m_photos = std::move(photos);
    m_index = target;
    m_direction = 0;
    m_seen.clear();
    endResetModel();
    if (count() < 2)
        m_timer.stop();
    load();
}

void ViewerSession::scan(bool restoring, const QString &opened, const std::function<void()> &say)
{
    const auto request = ++m_scan;
    if (m_folder.isEmpty())
        return;
    ++m_scansRunning;
    emit stateChanged();
    struct Scan {
        bool asked;
        bool readable;
        QList<Photo> photos;
    };
    // Off the GUI thread, because macOS may ask about the folder before it answers.
    (void)QtConcurrent::run([folder = m_folder, sort = m_sort, group = m_group, stars = m_onlyStars,
                             favorites = m_stars.paths] {
        QElapsedTimer timer;
        timer.start();
#ifdef Q_OS_MACOS
        // macOS asks about the folder here, apart from the time it takes to read a large one.
        DIR *directory = opendir(QFile::encodeName(folder).constData());
        const bool readable = directory && closedir(directory) == 0;
#else
        const bool readable = QDir(folder).isReadable();
#endif
        // macOS doesn't report its question, but only a person takes this long to answer.
        const bool asked = timer.elapsed() > 500;
        return Scan{asked, readable, scanFolder(folder, sort, group, stars, favorites)};
    }).then(this, [this, request, restoring, opened, say, stars = m_onlyStars](Scan result) {
            --m_scansRunning;
            m_folderAsked |= result.asked;
            if (request != m_scan) {
                emit stateChanged();
                return;
            }
            m_folderPending = false;
            const auto announce = qScopeGuard([this] { emit stateChanged(); });
            auto photos = std::move(result.photos);
            if (restoring) {
                if (photos.isEmpty()) {
                    m_folder.clear();
                    return;
                }
                emit viewerRequested();
            }
            if (!result.readable) {
                m_onlyStars = m_starsShown;
                if (!count() && !say)
                    fail(tr("Couldn’t open that folder"));
                return;
            }
            m_starsShown = stars;
            const auto selected = path();
            int row = -1;
            for (int i = 0; i < photos.size(); ++i) {
                if (!selected.isEmpty() && photos[i].alternate == selected) {
                    photos[i] = photos[i].turned();
                }
                if (photos[i].path == selected) {
                    row = i;
                    break;
                }
            }
            if (row == -1) {
                if (!selected.isEmpty() && !m_onlyStars && (count() == 1 || selected == opened))
                    return;
                const int next = photos.isEmpty() ? -1 : qBound(0, m_index, int(photos.size()) - 1);
                if (next >= 0)
                    arrange(photos[next]);
                resetAlbum(std::move(photos), next);
                if (!count() && !m_onlyStars)
                    fail(tr("No photos found in this folder"));
                if (say)
                    say();
                return;
            }
            // Opened by itself, a RAW showed the JPEG inside it. In a stack it is developed.
            const bool develops = Imaging::isRaw(path())
                && m_photos.at(m_index).alternate.isEmpty() && !photos.at(row).alternate.isEmpty();
            // A sort or filter refresh must not authorize writes to unseen replacements.
            auto selectedPhoto = m_photos.at(m_index);
            selectedPhoto.alternate = photos.at(row).alternate;
            selectedPhoto.picture = photos.at(row).picture;
            photos[row] = selectedPhoto;
            beginResetModel();
            m_photos = std::move(photos);
            m_index = row;
            m_seen.clear();
            endResetModel();
            if (count() < 2)
                m_timer.stop();
            if (develops) {
                m_cache.remove(selectedPhoto.key());
                startDecode(selectedPhoto, m_zoomed);
            }
            preload();
        });
}

void ViewerSession::select(int row)
{
    if (row < 0 || row >= count() || row == m_index)
        return;
    m_direction = row < m_index ? -1 : 1;
    m_index = row;
    m_digest.clear();
    if (arrange(m_photos[row]))
        emit dataChanged(createIndex(row, 0), createIndex(row, 0));
    if (!m_photos.at(row).unchanged())
        return retry();
    load();
}

void ViewerSession::step(int delta)
{
    qint64 row = qint64(m_index) + delta;
    if (m_loop && count() > 0)
        row = (row % count() + count()) % count();
    select(int(std::clamp<qint64>(row, 0, std::max(0, count() - 1))));
}

void ViewerSession::sendRowChanged()
{
    const auto row = createIndex(m_index, 0);
    emit dataChanged(row, row);
    emit stateChanged();
}

void ViewerSession::switchPair()
{
    if (pair().isEmpty())
        return;
    emit pairSwitching();
    m_photos[m_index] = m_photos.at(m_index).turned();
    m_rawFirst = rawFront();
    m_direction = 0; // Nobody is browsing, so a RAW develops at once.
    m_settings.setValue("rawFirst", m_rawFirst);
    emit preferencesChanged();
    load();
    sendRowChanged();
}

bool ViewerSession::rawFront() const { return !pair().isEmpty() && Imaging::isRaw(path()); }

bool ViewerSession::arrange(Photo &photo) const
{
    // The other file may be gone since the folder was read.
    if (photo.pair().isEmpty() || Imaging::isRaw(photo.path) == m_rawFirst || !QFileInfo::exists(photo.alternate))
        return false;
    photo = photo.turned();
    return true;
}

void ViewerSession::setDisplayProfile(const QColorSpace &target)
{
    if (target == m_frame->target)
        return;
    {
        QMutexLocker lock(&m_frame->mutex);
        m_frame->target = target;
    }
    displayChanged();
}

void ViewerSession::setDisplayHdr(bool hdr)
{
    if (hdr == m_hdr)
        return;
    m_hdr = hdr;
    displayChanged();
}

bool ViewerSession::showsHdr() const
{
    QMutexLocker lock(&m_frame->mutex);
    return Imaging::isHdr(m_frame->image);
}

void ViewerSession::displayChanged()
{
    ++m_profile;
    m_cache.clear();
    if (count()) {
        emit dataChanged(createIndex(0, 0), createIndex(count() - 1, 0), {Thumbnail});
        load();
    }
}

void ViewerSession::showFrame(const QImage &image)
{
    {
        QMutexLocker lock(&m_frame->mutex);
        m_frame->image = image;
        m_frame->path = path();
    }
    m_source = image.isNull() ? QString() : QString("image://photos/current/%1").arg(++m_sequence);
    emit frameChanged();
}

void ViewerSession::load(bool full)
{
    const auto revision = ++m_revision;
    m_settleTimer.stop();
    m_preloadRows.clear();
    m_pool.clear();
    m_previewPool.clear();
    m_detailsPool.clear();
    m_animation.stop();
    m_error.clear();
    m_errorAction.clear();
    m_resolve = {};
    m_busy = m_index >= 0;
    if (!full) {
        m_size = {};
        m_digest.clear();
        m_full = false;
        m_zoomed = false;
        showFrame({});
        // Before pathChanged, so the Dock never shows between the tour and the photo.
        if (!path().isEmpty())
            setTouring(false);
        emit pathChanged();
    }
    emit stateChanged();
    if (!m_busy)
        return;
    const auto photo = m_photos.at(m_index);
    // The details are ready long before the photo. Until then the last ones stand, so the text never goes blank.
    (void)QtConcurrent::run(&m_detailsPool, about, photo.path)
        .then(this, [this, revision](const About &found) {
            const auto &[details, region, camera] = found;
            if (revision != m_revision
                || (details.text == m_details && details.place == m_place && region == m_region
                    && camera == m_camera))
                return;
            m_details = details.text;
            m_place = details.place;
            m_region = region;
            m_camera = camera;
            emit detailsChanged();
        });
    const auto key = photo.key();
    m_cache.setMaxCost(cacheBudgetKiB());
    preload();
    if (!full && photo.unchanged()) {
        if (const auto hit = m_cache.object(key))
            return display(*hit, false);
        if (Imaging::isRaw(photo.path)) {
            // Keep first frames responsive even when both decode workers are developing older RAWs.
            (void)QtConcurrent::run(&m_previewPool, decodePreview, photo, m_frame->target)
                .then(this, [this, revision, key](const DecodedPhoto &preview) {
                    if (revision != m_revision)
                        return;
                    cache(key, preview);
                    display(preview, false);
                });
            return;
        }
    }
    startDecode(photo, full);
}

void ViewerSession::startDecode(const Photo &photo, bool full)
{
    (void)QtConcurrent::run(&m_pool, decode, photo, full ? QSize() : previewSize(), m_frame->target, m_hdr)
        .then(this, [this, revision = m_revision, full, key = photo.key()](const DecodedPhoto &result) {
            if (revision != m_revision)
                return;
            if (!full)
                cache(key, result);
            display(result, full);
        });
}

void ViewerSession::display(const DecodedPhoto &result, bool full)
{
    if (result.preview) {
        const auto revision = m_revision;
        const auto photo = m_photos.at(m_index);
        if (!result.image.isNull() && photo.unchanged()) {
            m_size = result.original;
            showFrame(result.image);
            emit stateChanged();
        }
        if (revision != m_revision)
            return;
        // Give repeated arrow presses a chance to skip expensive development.
        if (m_direction && !playing() && !m_zoomed && !m_source.isEmpty())
            m_settleTimer.start();
        else
            startDecode(photo, m_zoomed);
        return;
    }
    if (result.changed) {
        // Let an application finish writing, then show its version without interrupting.
        QTimer::singleShot(250, this, [this, full, revision = m_revision] {
            if (revision != m_revision)
                return;
            const bool zoomed = m_zoomed;
            replaceCurrent();
            load(full);
            m_zoomed = zoomed;
            sendRowChanged();
        });
        return;
    }
    m_busy = false;
    if (!result.image.isNull()) {
        m_size = result.original;
        // The JPEG inside a RAW can be full size too, and zooming still develops the RAW.
        m_full = full || (!Imaging::isRaw(path()) && m_size == result.image.size());
        m_digest = result.digest;
        showFrame(result.image);
        m_animation.start(path());
        if (!m_photoOpened) {
            m_photoOpened = true;
            m_settings.setValue("photoOpened", true);
            emit preferencesChanged();
        }
        if (m_zoomed && !m_full)
            return zoomed(true);
    } else {
        // Without a digest, the frame on screen may belong to a replaced file. Zoomed this early,
        // the photo hasn't had its fit view yet, so load that: a JPEG inside a RAW may still show.
        if (full && m_digest.isEmpty())
            load();
        else if (!full)
            showFrame({});
        return fail(tr("Couldn’t open this photo"), tr("Try again"), [this] { retry(); });
    }
    emit stateChanged();
}

void ViewerSession::cache(const QString &key, const DecodedPhoto &photo)
{
    if (!photo.image.isNull())
        m_cache.insert(key, new DecodedPhoto(photo), photo.image.sizeInBytes() / 1024 + 1);
}

QList<int> preloadRows(int index, int count, int direction, qsizetype cacheKiB)
{
    // Budget 16 MiB per 2048-square RGBA preview and reserve one for the current photo.
    const auto limit = cacheKiB / (16 * 1024) - 1;
    if (index < 0 || index >= count || limit < 1)
        return {};
    QList<int> rows;
    for (const int offset : {1, -1, 2, -2, 3, 4, 5}) {
        if (!direction && offset > 2)
            break;
        const int row = index + (direction < 0 ? -offset : offset);
        if (row < 0 || row >= count)
            continue;
        rows.append(row);
        if (rows.size() == limit)
            break;
    }
    return rows;
}

void ViewerSession::preload()
{
    m_preloadRows = preloadRows(m_index, count(), m_direction, m_cache.maxCost());
    preloadNext();
}

void ViewerSession::preloadNext()
{
    // A slow camera preview shouldn't hold up all the photos behind it.
    // Keep the foreground pools free and replace queued rows on each step.
    const int workers = m_cache.maxCost() >= 128 * 1024 ? 2 : 1;
    while (m_preloading.size() < workers && !m_preloadRows.isEmpty()) {
        const int row = m_preloadRows.takeFirst();
        if (arrange(m_photos[row]))
            emit dataChanged(createIndex(row, 0), createIndex(row, 0));
        const auto item = m_photos.at(row);
        const auto key = item.key();
        if (m_cache.contains(key) || m_preloading.contains(key))
            continue;
        m_preloading.insert(key);
        (void)QtConcurrent::run([item, bounds = previewSize(), target = m_frame->target, hdr = m_hdr] {
            if (Imaging::isRaw(item.path))
                return decodePreview(item, target);
            const auto size = bounds.boundedTo({2048, 2048});
            auto result = decode(item, size, target, hdr);
            result.preview = size != bounds && result.image.size() != result.original;
            return result;
        }).then(this, [this, profile = m_profile, row, key](const DecodedPhoto &photo) {
            m_preloading.remove(key);
            if (profile != m_profile)
                return preload();
            if (row < count() && m_photos.at(row).key() == key && !m_cache.contains(key))
                cache(key, photo);
            preloadNext();
        });
    }
}

void ViewerSession::zoomed(bool active)
{
    m_zoomed = active;
    if (active && !m_full && (!m_busy || m_settleTimer.isActive()) && !m_source.isEmpty()) {
        const auto key = m_photos.at(m_index).key();
        replaceCurrent();
        load(true);
        if (m_photos.at(m_index).key() != key)
            sendRowChanged();
    }
}

void ViewerSession::retry()
{
    if (m_index < 0)
        return;
    replaceCurrent();
    m_cache.remove(m_photos.at(m_index).key());
    load();
    sendRowChanged();
}

bool ViewerSession::verifyCurrent()
{
    auto &photo = m_photos[m_index];
    if (photo.unchanged())
        return true;
    // A Finder tag also updates the file version. Only different contents make another photo.
    Photo now(photo.path);
    now.alternate = photo.alternate;
    now.picture = photo.picture;
    if (m_digest.isEmpty() || fileDigest(photo.path) != m_digest || !now.unchanged())
        return false;
    if (const int angle = m_angles.take(photo.key()))
        m_angles.insert(now.key(), angle);
    photo = now;
    return true;
}

void ViewerSession::replaceCurrent()
{
    if (verifyCurrent())
        return;
    auto &photo = m_photos[m_index];
    m_angles.remove(photo.key());
    m_digest.clear();
    Photo now(photo.path);
    now.alternate = photo.alternate;
    now.picture = photo.picture;
    photo = now;
}

void ViewerSession::fail(const QString &message, const QString &action,
                         std::function<void()> resolve)
{
    m_error = message;
    m_errorAction = action;
    m_resolve = std::move(resolve);
    emit stateChanged();
    if (!message.isEmpty())
        emit failed();
}

void ViewerSession::resolveError()
{
    const auto resolve = std::exchange(m_resolve, {});
    clearError();
    if (resolve)
        resolve();
}

void ViewerSession::clearError() { fail({}); }

void ViewerSession::toggleFavorite()
{
    if (m_index < 0)
        return;
    if (!m_stars.setFavorite(path(), !favorite()))
        return fail(tr("Couldn’t update favorites"), tr("Try again"), [this] { toggleFavorite(); });
    sendRowChanged();
    if (m_onlyStars)
        scan();
}

void ViewerSession::toggleFavorites()
{
    m_onlyStars = !m_onlyStars;
    m_timer.stop();
    emit stateChanged();
    scan();
}

void ViewerSession::rotate(int degrees)
{
    if (m_index < 0 || m_busy || m_source.isEmpty() || degrees % 90)
        return;
    const auto key = m_photos.at(m_index).key();
    const int angle = (rotation() + degrees % 360 + 360) % 360;
    if (angle)
        m_angles.insert(key, angle);
    else
        m_angles.remove(key);
    emit stateChanged();
}

void ViewerSession::save()
{
    if (!canSave())
        return fail(tr("This photo’s rotation can’t be saved"));
    const bool same = verifyCurrent();
    const auto &photo = m_photos.at(m_index);
    switch (same ? Imaging::saveRotation(photo, rotation()) : Imaging::SaveResult::Changed) {
    case Imaging::SaveResult::Saved:
        break;
    case Imaging::SaveResult::Changed:
        return fail(tr("Photo changed, so the rotation wasn’t saved"), tr("Reload"), [this] { retry(); });
    case Imaging::SaveResult::Unsupported:
        return fail(tr("This photo’s rotation can’t be saved"));
    case Imaging::SaveResult::Failed:
        return fail(tr("Couldn’t save the rotation"), tr("Try again"), [this] { save(); });
    }
    m_angles.remove(photo.key());
    retry();
    scan();
}

void ViewerSession::copyPhoto()
{
    if (path().isEmpty() || m_source.isEmpty())
        return;
    QImage image;
    {
        QMutexLocker lock(&m_frame->mutex);
        image = m_frame->image;
    }
    if (image.isNull())
        return;
    const auto file = QUrl::fromLocalFile(path());
    const auto put = [file, turn = QTransform().rotate(rotation())](const QImage &photo) {
        auto *mime = new QMimeData;
        mime->setImageData(turn.isIdentity() ? photo : photo.transformed(turn));
        mime->setUrls({file});
        QGuiApplication::clipboard()->setMimeData(mime);
    };
    const auto request = ++m_copy;
    put(image);
    emit copied();
    // A moving photo can show full-size frames although its first one was scaled down.
    if ((m_full || (!Imaging::isRaw(path()) && image.size() == m_size)) && !Imaging::isHdr(image))
        return;
    // The screen has a smaller or brighter version, or the JPEG inside a RAW. All of the photo takes its place, unless something else was copied since.
    (void)QtConcurrent::run(decode, m_photos.at(m_index), QSize(), m_frame->target, false)
        .then(this, [this, request, file, put](const DecodedPhoto &full) {
            const auto *copied = QGuiApplication::clipboard()->mimeData();
            if (request == m_copy && !full.image.isNull() && copied && copied->urls().value(0) == file)
                put(full.image);
        });
}

void ViewerSession::copyPath()
{
    if (path().isEmpty())
        return;
    QGuiApplication::clipboard()->setText(path());
    emit copied();
}

void ViewerSession::revealInFileManager()
{
    if (!path().isEmpty())
        ::revealInFileManager(path());
}

void ViewerSession::share(QWindow *window, const QRectF &anchor)
{
    if (!path().isEmpty())
        shareFile(path(), window, anchor);
}

void ViewerSession::openInFailed(const QString &app)
{
    fail(tr("Couldn’t open this photo in %1").arg(app));
}

void ViewerSession::trash()
{
    if (m_index < 0 || m_busy || m_source.isEmpty())
        return;
    const auto current = path();
    const bool exists = QFileInfo::exists(current);
    if (exists && !verifyCurrent())
        return fail(tr("Photo changed, so it wasn’t deleted"), tr("Reload"), [this] { retry(); });
    QString message, inTrash;
    if (!moveToTrash(current, &message, &inTrash)) {
        if (!exists)
            return fail(message);
        return fail(message, tr("Try again"), [this] { trash(); });
    }
    m_timer.stop();
    if (!inTrash.isEmpty())
        m_trashed.append({m_photos.at(m_index), Photo(inTrash), m_index, rotation(), favorite()});
    m_angles.remove(m_photos.at(m_index).key());
    const bool starFailed = favorite() && !m_stars.setFavorite(current, false);
    auto items = m_photos;
    if (!pair().isEmpty())
        items[m_index] = Photo(items.at(m_index).alternate);
    else
        items.removeAt(m_index);
    const int next = qMin(m_index, int(items.size()) - 1);
    if (next >= 0)
        arrange(items[next]);
    resetAlbum(std::move(items), next);
    const auto say = [this, starFailed] {
        if (starFailed)
            return fail(tr("Moved to Trash, but still in favorites"));
        if (!canUndoTrash())
            return;
        if (count())
            emit trashed();
        else // There is no filmstrip to say it.
            fail(tr("Moved to Trash"), tr("Undo"), [this] { undoTrash(); });
    };
    if (m_scansRunning)
        scan(false, {}, say); // The one under way still counts the photo.
    else
        ++m_scan;
    say();
}

void ViewerSession::undoTrash()
{
    if (m_trashed.isEmpty())
        return;
    const auto last = m_trashed.constLast();
    const auto file = last.original.path;
    if (QFileInfo::exists(file))
        return fail(tr("Another file has taken this photo’s place"));
    if (!last.inTrash.unchanged()) {
        m_trashed.removeLast();
        return fail(tr("That photo is no longer in the Trash"));
    }
    if (!restoreFromTrash(last.inTrash.path, file))
        return fail(tr("Couldn’t put the photo back"), tr("Try again"), [this] { undoTrash(); });
    m_trashed.removeLast();
    clearError();
    Photo photo(file);
    photo.alternate = last.original.alternate;
    if (last.angle)
        m_angles.insert(photo.key(), last.angle);
    const bool starFailed = last.favorite && !m_stars.setFavorite(file, true);
    if (QFileInfo(file).absolutePath() != m_folder || (m_onlyStars && !last.favorite)) {
        openPath(file);
    } else {
        // Its RAW, JPEG or HEIC may stand in its place.
        auto items = m_photos;
        const auto pair = std::ranges::find_if(items, [&](const Photo &item) {
            return !photo.alternate.isEmpty() && item.path == photo.alternate;
        });
        int row = qMin(last.row, int(items.size()));
        if (pair == items.end()) {
            items.insert(row, photo);
        } else {
            row = int(pair - items.begin());
            *pair = photo;
        }
        resetAlbum(std::move(items), row);
        scan(); // The folder may have changed since.
    }
    if (starFailed)
        fail(tr("Couldn’t update favorites"));
}

void ViewerSession::togglePlay()
{
    if (playing())
        m_timer.stop();
    else if (count() > 1) {
        m_seen.clear();
        m_timer.start();
    }
    emit stateChanged();
}

void ViewerSession::setActive(bool active)
{
    if (!active && playing())
        togglePlay();
    // The photo may have been edited in another app meanwhile. One that is gone stays on screen.
    if (active && m_index >= 0 && !m_busy && QFileInfo::exists(path()) && !verifyCurrent())
        retry();
}

void ViewerSession::advance()
{
    if (m_busy)
        return;
    if (m_shuffle) {
        m_seen.insert(m_index);
        if (m_seen.size() >= count()) {
            if (!m_loop)
                return togglePlay();
            m_seen = {m_index};
        }
        int row = QRandomGenerator::global()->bounded(count());
        while (m_seen.contains(row))
            row = (row + 1) % count();
        select(row);
    } else if (m_index + 1 < count()) {
        step(1);
    } else if (m_loop) {
        select(0);
    } else {
        togglePlay();
    }
}

void ViewerSession::setInterval(int seconds)
{
    m_timer.setInterval(qBound(1, seconds, 3600) * 1000);
    m_settings.setValue("interval", interval());
    emit preferencesChanged();
}

void ViewerSession::setSortMode(int order)
{
    m_sort = qBound(0, order, 2);
    m_settings.setValue("order", m_sort);
    emit preferencesChanged();
    scan();
}

void ViewerSession::setGroupRaw(bool group)
{
    m_group = group;
    m_settings.setValue("group", group);
    emit preferencesChanged();
    scan();
}

void ViewerSession::setShuffle(bool shuffle)
{
    m_shuffle = shuffle;
    m_seen.clear();
    m_settings.setValue("shuffle", shuffle);
    emit preferencesChanged();
}

void ViewerSession::setLoop(bool loop)
{
    m_loop = loop;
    m_settings.setValue("loop", m_loop);
    m_settings.remove("repeat");
    emit preferencesChanged();
}

void ViewerSession::setConfirmTrash(bool confirmTrash)
{
    m_confirmTrash = confirmTrash;
    m_settings.setValue("confirmTrash", m_confirmTrash);
    emit preferencesChanged();
}

void ViewerSession::setReopenLastFolder(bool reopenLastFolder)
{
    m_reopenLastFolder = reopenLastFolder;
    m_settings.setValue("reopenLastFolder", m_reopenLastFolder);
    emit preferencesChanged();
}

void ViewerSession::setScrollChangesPhoto(bool scrollChangesPhoto)
{
    m_scrollChangesPhoto = scrollChangesPhoto;
    m_settings.setValue("scrollChangesPhoto", m_scrollChangesPhoto);
    emit preferencesChanged();
}

void ViewerSession::setDim(int dim)
{
    m_dim = qBound(0, dim, 100);
    m_settings.setValue("dim", m_dim);
    emit preferencesChanged();
}

void ViewerSession::setHideControlsAfter(int hideControlsAfter)
{
    m_hideControlsAfter = validIdleSeconds(hideControlsAfter);
    m_settings.setValue("hideControlsAfter", m_hideControlsAfter);
    emit preferencesChanged();
}

void ViewerSession::setFilmstripOnOpen(bool filmstripOnOpen)
{
    m_filmstripOnOpen = filmstripOnOpen;
    m_settings.setValue("filmstripOnOpen", m_filmstripOnOpen);
    emit preferencesChanged();
}

void ViewerSession::setMaps(bool maps)
{
    m_maps = maps;
    m_settings.setValue("maps", m_maps);
    emit preferencesChanged();
}

void ViewerSession::setTouring(bool touring)
{
    if (m_touring == touring)
        return;
    m_touring = touring;
    emit touringChanged();
}
