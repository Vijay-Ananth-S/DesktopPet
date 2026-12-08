#pragma once

// SettingsManager.h
// -----------------
// Reads and writes settings.json. Uses QtCore's JSON classes (not the GUI).
//
// Safety:
//   * Writes go through QSaveFile: the new file is written to a temp file and
//     swapped in atomically, so a crash mid-save never leaves half a file.
//   * A corrupted file is renamed to settings.json.bad and defaults are used.
//   * Unknown keys are ignored and missing keys get defaults, so older and
//     newer app versions can share the same file.
//   * save() is debounced: many quick changes (e.g. dragging) = one write.

#include <QHash>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <optional>

namespace desktoppet {

struct WindowState {
    std::optional<QRect> geometry;
    bool visible = false;
};

struct Settings {
    QString characterId;           // empty = first character
    bool autoRotate = true;
    int rotationMinutes = 5;
    bool sleeping = false;
    std::optional<QPoint> petPosition;
    WindowState notepad;
    WindowState todo{std::nullopt, true};  // To-Do panel visible by default
    bool todoOnTop = true;
    bool wander = true;            // pet takes short walks
    bool chatty = true;            // speech bubbles (reminders always show)
    int napAfterMinutes = 10;      // auto-nap when the mouse is still; 0 = never
    QStringList firedReminders;    // reminders already shown today (internal)
    // In-app shortcuts only (never global hooks). Values use Qt's
    // QKeySequence text format, e.g. "Ctrl+T".
    QHash<QString, QString> shortcuts{
        {QStringLiteral("showTodo"), QStringLiteral("Ctrl+T")},
        {QStringLiteral("hideNotepad"), QStringLiteral("Esc")},
    };
};

class SettingsManager : public QObject {
    Q_OBJECT
public:
    explicit SettingsManager(QString path, QObject* parent = nullptr);

    bool load();                      // false if the file was corrupt (defaults used)
    Settings& settings() { return m_settings; }
    const Settings& settings() const { return m_settings; }

    void scheduleSave();              // debounced, ~0.5 s
    bool saveNow();

private:
    QString m_path;
    Settings m_settings;
    QTimer m_saveTimer;
};

}  // namespace desktoppet
