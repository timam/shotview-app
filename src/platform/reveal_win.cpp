#include "reveal.h"

#include <QDir>
#include <QProcess>

void revealInFileManager(const QString &path)
{
    QProcess explorer;
    explorer.setProgram("explorer.exe");
    explorer.setNativeArguments(QStringLiteral("/select,\"%1\"").arg(QDir::toNativeSeparators(path)));
    explorer.startDetached();
}
