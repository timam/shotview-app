#include "imaging/cameras.h"

#include "imaging/photoinfo.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QRegularExpression>

#include <algorithm>

namespace {

using Pattern = QRegularExpression;

const QString roman[] = {"ii", "iii", "iv", "v", "vi", "vii", "viii", "ix"};

QString withoutMaker(const QString &model, const QString &maker)
{
    return model.startsWith(maker + ' ', Qt::CaseInsensitive) ? model.mid(maker.size() + 1) : model;
}

// One short form for a drawing's file name and a camera's own model name: "a7-iv" and "ILCE-7M4"
// both give "7mk4".
QString shortName(QString name)
{
    static const Pattern gaps("[\\s_()]+"), edges("^-+|-+$");
    static const Pattern line("^(alpha|lumix|cyber-shot|finepix|coolpix|exilim|easyshare|om-d|om-system|"
                              "tough|eos|pen(?=-e-))-");
    static const Pattern code("^(ilce|ilca|ilme|slt|dslr|dsc)-"), alpha("^a(?=\\d)");
    static const Pattern number("(?<=\\d)-([2-9])$");                 // NIKON Z6_3
    static const Pattern letter("(?<=\\d)([rsc]?)m([2-9])(?=[a-z]?$)"); // ILCE-7RM5, EOS R5m2
    static const Pattern numeral(
        "-?(?:mark-?|-|(?<=\\d)|(?<=\\dr))(viii|vii|vi|ix|iv|v|iii|ii)(?=[ex]?$)"); // E-M1MarkIII, s5-iix
    name = name.toLower().replace(gaps, "-").remove(edges);
    name.remove(line).remove(code).remove(alpha);
    name.replace(number, "mk\\1").replace(letter, "\\1mk\\2");
    if (const auto match = numeral.match(name); match.hasMatch()) {
        const int at = int(std::find(std::begin(roman), std::end(roman), match.captured(1)) - roman);
        name.replace(match.capturedStart(), match.capturedLength(), "mk" + QString::number(at + 2));
    }
    return name.remove('-');
}

struct Drawings {
    QStringList makers;
    QHash<QString, QString> byName; // "sony/7mk4" → "sony/a7-iv"
};

const Drawings &drawings()
{
    static const Drawings all = [] {
        Drawings found;
        const QDir root(":/cameras");
        found.makers = root.entryList(QDir::Dirs);
        QFile names(":/cameras/names.tsv");
        if (names.open(QIODevice::ReadOnly | QIODevice::Text))
            while (!names.atEnd()) {
                const auto row = QString::fromUtf8(names.readLine()).trimmed().split('\t');
                const QString maker = row[0].section('/', 0, 0);
                if (row.size() == 2)
                    found.byName.insert(maker + '/' + shortName(withoutMaker(row[1], maker)), row[0]);
            }
        // After the list, so that a drawing of its own always wins.
        for (const auto &maker : found.makers)
            for (const auto &file : QDir(root.filePath(maker)).entryList({"*.svg"}))
                found.byName.insert(maker + '/' + shortName(file.chopped(4)),
                                    maker + '/' + file.chopped(4));
        return found;
    }();
    return all;
}

// "ILCE-7M4" → "A7 IV", "NIKON Z6_3" → "Z6 III". Names that read well stay as the camera wrote them.
QString readable(QString name, const QString &maker)
{
    static const Pattern alpha("^ILC[EA]-(?=\\d)"), space("^Z (?=\\d|f$)");
    static const Pattern code("^(ILCE|ILME|SLT|DSLR|DSC|DC|DMC)-");
    static const Pattern mark("(?<=\\d)([A-Z]?) ?Mark ?(?=[IVX]+$)");
    static const Pattern number("(?<=\\d)(?:_|([RSC]?)[Mm])([2-9])([A-Z]?)$");
    name.replace(alpha, "A").remove(code).replace(space, "Z");
    name.replace(mark, "\\1 Mark ");
    if (const auto match = number.match(name); match.hasMatch())
        name = name.left(match.capturedStart()) + match.captured(1)
               + (maker == "canon" ? " Mark " : " ") + roman[match.captured(2).toInt() - 2].toUpper()
               + match.captured(3);
    return name;
}

} // namespace

Imaging::Camera Imaging::findCamera(const QString &make, const QString &model)
{
    if (model.isEmpty())
        return {};
    const auto &all = drawings();
    // Pentax cameras name Ricoh as their maker. Olympus cameras became OM System.
    QString maker = make.contains("OM Digital", Qt::CaseInsensitive)       ? "olympus"
                    : make.startsWith("Hewlett", Qt::CaseInsensitive) ? "hp"
                                                                      : QString();
    for (const auto &known : all.makers)
        if (model.startsWith(known + ' ', Qt::CaseInsensitive))
            maker = known;
    for (const auto &known : all.makers)
        if (maker.isEmpty() && make.contains(known, Qt::CaseInsensitive))
            maker = known;
    if (maker.isEmpty())
        return {{}, makerName(make), model};

    const QString own = withoutMaker(model, maker);
    const auto at = make.indexOf(maker, 0, Qt::CaseInsensitive);
    QString shown = at < 0 ? model.left(maker.size()) : make.mid(at, maker.size());
    if (make.contains("OM Digital", Qt::CaseInsensitive))
        shown = "OM System";
    else if (maker == "hp")
        shown = "HP";
    else if (shown == shown.toUpper())
        shown = shown.left(1) + shown.mid(1).toLower();
    return {all.byName.value(maker + '/' + shortName(own)), shown, readable(own, maker)};
}
