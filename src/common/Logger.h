#pragma once

// Logger.h
// --------
// Routes Qt's qDebug/qInfo/qWarning/qCritical output to
// %LOCALAPPDATA%\DesktopPet\logs\desktoppet.log (and to the console when
// one exists). The file is rotated at ~1 MB, keeping one old copy.
// Logs contain app events only - never the text of your notes.

#include <QString>

namespace desktoppet {

class Logger {
public:
    static void install(const QString& logsDir);
};

}  // namespace desktoppet
