#pragma once

// Application.h
// -------------
// The composition root: creates every module, connects their signals, and
// owns their lifetimes. Modules don't know about each other directly - they
// are wired together only here. Adding a feature later (reminders, a second
// pet, a calculator...) means creating its module and adding a few connect()
// calls here, without rewriting existing modules.

#include <QApplication>
#include <QLockFile>

#include <memory>

class QMenu;
class QSystemTrayIcon;
class QAction;

namespace desktoppet {

class DatabaseManager;
class NotepadController;
class NotepadWindow;
class PetAnimator;
class PetBehaviour;
class ReminderService;
class SpeechBubble;
class PetController;
class PetWindow;
class SettingsManager;
class TodoManager;
class TodoWindow;

class Application {
public:
    Application(int& argc, char** argv);
    ~Application();

    int run();

private:
    bool initialise();
    void createPet();
    void createNotepadAndTodo();
    void createMenus();
    void createBehaviours();
    void restoreWindows();
    void saveWindowState();
    void openNotepad();
    void showTodo();
    void notify(const QString& message);
    void quit();

    QApplication m_app;
    std::unique_ptr<QLockFile> m_lock;
    std::unique_ptr<SettingsManager> m_settings;
    std::unique_ptr<DatabaseManager> m_db;
    std::unique_ptr<TodoManager> m_todo;
    std::unique_ptr<NotepadController> m_notepadController;
    std::unique_ptr<PetAnimator> m_animator;
    std::unique_ptr<PetWindow> m_petWindow;
    std::unique_ptr<PetController> m_pet;
    std::unique_ptr<NotepadWindow> m_notepad;
    std::unique_ptr<TodoWindow> m_todoWindow;
    std::unique_ptr<SpeechBubble> m_bubble;
    std::unique_ptr<PetBehaviour> m_behaviour;
    std::unique_ptr<ReminderService> m_reminders;
    std::unique_ptr<QMenu> m_menu;
    QSystemTrayIcon* m_tray = nullptr;
    QAction* m_sleepAction = nullptr;
    QAction* m_autoRotateAction = nullptr;
    QList<QAction*> m_characterActions;

    QString m_assetsOverride;
    int m_rotationSecondsOverride = 0;
    QString m_pendingNotice;
    bool m_quitting = false;
};

}  // namespace desktoppet
