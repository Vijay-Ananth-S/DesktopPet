#pragma once

// AppPaths.h
// ----------
// Where user data lives. NEVER inside the installed package, so upgrading or
// reinstalling the app cannot touch the user's notes.
//
//   Windows: %LOCALAPPDATA%\DesktopPet\   (e.g. C:\Users\you\AppData\Local\DesktopPet)
//   Linux:   ~/.local/share/DesktopPet/   (development only)
//
// Override with --data-dir or the DESKTOPPET_DATA_DIR environment variable
// (handy for testing with a throw-away folder).

#include <QString>

namespace desktoppet {

class AppPaths {
public:
    static void setOverride(const QString& dir);
    static QString dataDir();
    static QString databaseFile();   // notes.db
    static QString settingsFile();   // settings.json
    static QString logsDir();        // logs/
    static QString lockFile();       // prevents two copies writing the same DB
};

}  // namespace desktoppet
