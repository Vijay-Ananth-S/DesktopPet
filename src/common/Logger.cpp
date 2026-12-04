#include "Logger.h"

#include <QDateTime>
#include <QFile>
#include <QMutex>
#include <QTextStream>

#include <cstdio>

namespace desktoppet {

namespace {

QString g_logPath;
QMutex g_mutex;
constexpr qint64 kMaxLogBytes = 1024 * 1024;

void handler(QtMsgType type, const QMessageLogContext&, const QString& message)
{
    const char* level = "DEBUG";
    switch (type) {
    case QtDebugMsg: level = "DEBUG"; break;
    case QtInfoMsg: level = "INFO"; break;
    case QtWarningMsg: level = "WARN"; break;
    case QtCriticalMsg: level = "ERROR"; break;
    case QtFatalMsg: level = "FATAL"; break;
    }
    const QString line = QStringLiteral("%1 [%2] %3\n")
                             .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs),
                                  QLatin1String(level), message);

    QMutexLocker lock(&g_mutex);
    std::fputs(line.toLocal8Bit().constData(), stderr);
    if (g_logPath.isEmpty()) {
        return;
    }
    QFile file(g_logPath);
    if (file.size() > kMaxLogBytes) {
        QFile::remove(g_logPath + QStringLiteral(".1"));
        QFile::rename(g_logPath, g_logPath + QStringLiteral(".1"));
    }
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        file.write(line.toUtf8());
    }
}

}  // namespace

void Logger::install(const QString& logsDir)
{
    g_logPath = logsDir + QStringLiteral("/desktoppet.log");
    qInstallMessageHandler(handler);
}

}  // namespace desktoppet
