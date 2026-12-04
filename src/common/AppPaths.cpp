#include "AppPaths.h"

#include "AppConfig.h"

#include <QDir>
#include <QStandardPaths>

namespace desktoppet {

namespace {
QString& overrideDir()
{
    static QString dir;
    return dir;
}
}  // namespace

void AppPaths::setOverride(const QString& dir)
{
    overrideDir() = dir;
}

QString AppPaths::dataDir()
{
    QString dir = overrideDir();
    if (dir.isEmpty()) {
        dir = qEnvironmentVariable("DESKTOPPET_DATA_DIR");
    }
    if (dir.isEmpty()) {
        // GenericDataLocation is %LOCALAPPDATA% on Windows.
        dir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
            + QLatin1Char('/') + QLatin1String(config::kAppName);
    }
    QDir().mkpath(dir);
    return QDir(dir).absolutePath();
}

QString AppPaths::databaseFile() { return dataDir() + QStringLiteral("/notes.db"); }
QString AppPaths::settingsFile() { return dataDir() + QStringLiteral("/settings.json"); }
QString AppPaths::lockFile() { return dataDir() + QStringLiteral("/desktoppet.lock"); }

QString AppPaths::logsDir()
{
    const QString dir = dataDir() + QStringLiteral("/logs");
    QDir().mkpath(dir);
    return dir;
}

}  // namespace desktoppet
