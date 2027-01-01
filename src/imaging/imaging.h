#pragma once

#include <QImage>
#include <QObject>
#include <QPointF>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTimer>

struct Photo;

namespace Imaging {

// An empty maximum requests native pixels, which develops a RAW. With a maximum, a RAW shows the
// camera's JPEG inside it when that is large enough, unless developed is set.
// originalSize includes EXIF orientation.
// Results retain the source color space, or are Display P3. Untagged images are treated as sRGB.
// With hdr, a photo that holds light above white keeps it: see isHdr().
QImage load(const QString &path, QSize maxSize, QString *error, QSize *originalSize = nullptr,
            bool hdr = false, bool developed = false);
// The pixels are floats, encoded like Display P3, where 1 is white and more is brighter than white.
bool isHdr(const QImage &image);
bool isRaw(const QString &path);
// The camera's picture inside a RAW, for immediate display only. It may be small or cropped.
QImage rawPreview(const QString &path, QSize bounds, QSize *originalSize = nullptr);
// The small picture a camera saves inside the photo. Fast, but an editor may leave an outdated one,
// so show it only until load() is ready. Null when the file has none.
QImage storedThumbnail(const QString &path);
#ifdef Q_OS_MACOS
// The small picture iCloud keeps of a photo that isn't on this Mac, without downloading the photo.
// Null for any other photo, and when iCloud doesn't answer.
QImage cloudThumbnail(const QString &path, QSize bounds);
#endif
struct Details {
    QString text;  // The file name, then a label, two spaces and a value on each line.
    QPointF place; // (longitude, latitude), null when there is none.
    QString make, model; // As the camera wrote them.
};
Details details(const QString &path);
QStringList extensions();
// The final JPEG layout and file contents are checked again before atomic replacement.
bool canSave(const QString &path);
enum class SaveResult { Saved, Changed, Unsupported, Failed };
SaveResult saveRotation(const Photo &photo, int clockwiseDegrees);

class Animation final : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    void start(const QString &path);
    void stop();

signals:
    void frameReady(const QImage &image);

private:
    QTimer *m_playback = nullptr;
};

} // namespace Imaging
