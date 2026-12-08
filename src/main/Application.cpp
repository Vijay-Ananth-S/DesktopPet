#include "Application.h"

#include "common/AppConfig.h"
#include "common/AppPaths.h"
#include "common/Logger.h"
#include "notepad/NotepadController.h"
#include "notepad/NotepadWindow.h"
#include "pet/CharacterLibrary.h"
#include "pet/PetAnimator.h"
#include "pet/PetBehaviour.h"
#include "pet/PetController.h"
#include "pet/SpeechBubble.h"
#include "reminders/ReminderService.h"
#include "pet/PetWindow.h"
#include "storage/DatabaseManager.h"
#include "storage/SettingsManager.h"
#include "todo/TodoManager.h"
#include "todo/TodoWindow.h"
#include "ui/Theme.h"

#include <QActionGroup>
#include <QCommandLineParser>
#include <QDebug>
#include <QDesktopServices>
#include <QUrl>
#include <QIcon>
#include <QMenu>
#include <QMessageBox>
#include <QScreen>
#include <QSystemTrayIcon>
#include <QTimer>

namespace desktoppet {

namespace {

// Is (enough of) this rectangle on a connected screen? Protects against
// restoring a window onto a monitor that has since been unplugged.
bool isOnScreen(const QRect& r)
{
    for (QScreen* s : QGuiApplication::screens()) {
        if (s->availableGeometry().intersects(r.adjusted(20, 20, -20, -20))) {
            return true;
        }
    }
    return false;
}

// Move a rectangle so it lies fully inside the nearest screen's usable area
// (never under the taskbar, never half off-screen).
QRect clampToScreen(QRect r)
{
    QScreen* screen = QGuiApplication::screenAt(r.center());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect avail = screen->availableGeometry();
    r.setSize(r.size().boundedTo(avail.size()));
    r.moveLeft(qBound(avail.left(), r.left(), avail.right() - r.width()));
    r.moveTop(qBound(avail.top() + 30, r.top(), avail.bottom() - r.height()));  // 30: room for title bar
    return r;
}

}  // namespace

Application::Application(int& argc, char** argv)
    : m_app(argc, argv)
{
    QApplication::setApplicationName(QString::fromLatin1(config::kAppName));
    QApplication::setOrganizationName(QString::fromLatin1(config::kOrganization));
    QApplication::setApplicationVersion(QStringLiteral(DESKTOPPET_VERSION));
    // The pet and panels are "tool" windows; hiding them all must not quit.
    QApplication::setQuitOnLastWindowClosed(false);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Desktop Pet - notepad and To-Do companion"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption assets(QStringLiteral("assets"), QStringLiteral("Character assets folder."),
                              QStringLiteral("dir"));
    QCommandLineOption dataDir(QStringLiteral("data-dir"),
                               QStringLiteral("Folder for notes.db, settings.json and logs."),
                               QStringLiteral("dir"));
    QCommandLineOption rotation(QStringLiteral("rotation-seconds"),
                                QStringLiteral("Testing aid: rotate characters every N seconds."),
                                QStringLiteral("n"));
    parser.addOptions({assets, dataDir, rotation});
    parser.process(m_app);
    m_assetsOverride = parser.value(assets);
    m_rotationSecondsOverride = parser.value(rotation).toInt();
    if (parser.isSet(dataDir)) {
        AppPaths::setOverride(parser.value(dataDir));
    }
}

Application::~Application() = default;

int Application::run()
{
    if (!initialise()) {
        return 1;
    }
    return m_app.exec();
}

bool Application::initialise()
{
    Logger::install(AppPaths::logsDir());
    qInfo() << "Desktop Pet" << DESKTOPPET_VERSION << "starting; data folder:" << AppPaths::dataDir();

    // One running copy per user, so two instances never write the same DB.
    m_lock = std::make_unique<QLockFile>(AppPaths::lockFile());
    m_lock->setStaleLockTime(0);
    if (!m_lock->tryLock(100)) {
        qWarning() << "Another Desktop Pet is already running";
        QMessageBox::information(nullptr, QObject::tr("Desktop Pet"),
                                 QObject::tr("Desktop Pet is already running."));
        return false;
    }

    m_settings = std::make_unique<SettingsManager>(AppPaths::settingsFile());
    if (!m_settings->load()) {
        m_pendingNotice = QObject::tr("Your settings file was damaged and has been reset.");
    }

    m_db = std::make_unique<DatabaseManager>();
    const OpenResult db = m_db->open(AppPaths::databaseFile().toStdString());
    if (!db.message.empty()) {
        qWarning() << QString::fromStdString(db.message);
        m_pendingNotice = QString::fromStdString(db.message);
    }
    m_todo = std::make_unique<TodoManager>(db.ok ? m_db.get() : nullptr);
    m_todo->load();
    m_notepadController = std::make_unique<NotepadController>(*m_todo, db.ok ? m_db.get() : nullptr);
    m_notepadController->load();

    createPet();
    if (!m_pet) {
        return false;
    }
    createNotepadAndTodo();
    createBehaviours();
    createMenus();
    restoreWindows();

    QObject::connect(&m_app, &QCoreApplication::aboutToQuit, [this] {
        m_notepadController->flush();
        if (!m_quitting) {
            saveWindowState();  // e.g. Windows sign-out ends the app directly
        }
        m_quitting = true;
        m_settings->saveNow();
        m_db->close();
        qInfo() << "Desktop Pet stopped";
    });

    if (!m_pendingNotice.isEmpty()) {
        QTimer::singleShot(1500, [this] { notify(m_pendingNotice); });
    }
    QTimer::singleShot(1200, m_behaviour.get(), &PetBehaviour::greet);
    return true;
}

void Application::createPet()
{
    QStringList errors;
    const QString assetsRoot = CharacterLibrary::findAssetsRoot(m_assetsOverride);
    QVector<CharacterAsset> characters = CharacterLibrary::loadAll(assetsRoot, &errors);
    for (const QString& e : errors) {
        qWarning() << "Character skipped:" << e;
    }
    if (characters.isEmpty()) {
        qCritical() << "No characters found in" << assetsRoot;
        QMessageBox::critical(nullptr, QObject::tr("Desktop Pet"),
                              QObject::tr("No pet characters were found.\nLooked in: %1")
                                  .arg(assetsRoot.isEmpty() ? QStringLiteral("(no assets folder)") : assetsRoot));
        return;
    }
    qInfo() << "Loaded" << characters.size() << "characters from" << assetsRoot;

    const Settings& s = m_settings->settings();
    std::chrono::milliseconds interval = std::chrono::minutes(s.rotationMinutes);
    if (m_rotationSecondsOverride > 0) {
        interval = std::chrono::seconds(m_rotationSecondsOverride);
    }

    m_animator = std::make_unique<PetAnimator>();
    m_petWindow = std::make_unique<PetWindow>(m_animator.get());
    m_pet = std::make_unique<PetController>(characters, m_petWindow.get(), m_animator.get(), interval);

    int start = m_pet->indexOf(s.characterId);
    m_pet->start(start < 0 ? 0 : start, s.autoRotate, s.sleeping ? PetState::Sleeping : PetState::Awake);

    // Remember every change the user (or the rotation) makes.
    QObject::connect(m_pet.get(), &PetController::characterChanged, [this](int index) {
        m_settings->settings().characterId = m_pet->characters()[index].id;
        m_settings->scheduleSave();
    });
    QObject::connect(m_pet.get(), &PetController::stateChanged, [this](PetState state) {
        m_settings->settings().sleeping = state == PetState::Sleeping;
        m_settings->scheduleSave();
    });
    QObject::connect(m_pet.get(), &PetController::autoRotateChanged, [this](bool on) {
        m_settings->settings().autoRotate = on;
        m_settings->scheduleSave();
    });
    QObject::connect(m_petWindow.get(), &PetWindow::moved, [this](const QPoint& p) {
        m_settings->settings().petPosition = p;
        m_settings->scheduleSave();
    });
    QObject::connect(m_pet.get(), &PetController::notepadRequested, [this] { openNotepad(); });
    QObject::connect(m_pet.get(), &PetController::quitRequested, [this] { quit(); });
}

void Application::createNotepadAndTodo()
{
    Settings& s = m_settings->settings();

    m_notepad = std::make_unique<NotepadWindow>();
    m_notepad->setTextSilently(m_notepadController->text());
    m_notepad->setTaskCount(m_notepadController->taskLineCount());
    m_notepad->applyShortcuts(s.shortcuts);

    m_todoWindow = std::make_unique<TodoWindow>();
    m_todoWindow->setStayOnTop(s.todoOnTop);

    // Notepad -> controller -> tasks
    QObject::connect(m_notepad.get(), &NotepadWindow::textEdited, m_notepadController.get(),
                     &NotepadController::onTextEdited);
    QObject::connect(m_notepadController.get(), &NotepadController::textReplaced, m_notepad.get(),
                     &NotepadWindow::setTextSilently);
    QObject::connect(m_notepadController.get(), &NotepadController::synced, m_notepad.get(),
                     &NotepadWindow::setTaskCount);
    QObject::connect(m_notepad.get(), &NotepadWindow::showTodoRequested, [this] { showTodo(); });

    // Tasks -> panel (TodoManager is plain C++, so we use its listener hook)
    m_todo->addListener([this] { m_todoWindow->refresh(m_todo->tasks(), m_todo->stats()); });
    m_todoWindow->refresh(m_todo->tasks(), m_todo->stats());

    // Panel -> tasks
    QObject::connect(m_todoWindow.get(), &TodoWindow::completionToggled, [this](TaskId id, bool done) {
        if (m_todo->setCompleted(id, done) && done) {
            m_behaviour->celebrate(m_todo->stats().pending == 0);  // the pet cheers you on
        }
    });
    QObject::connect(m_todoWindow.get(), &TodoWindow::clearCompletedRequested, [this] {
        for (const Task& t : m_todo->tasks()) {
            if (t.completed) {
                m_notepadController->deleteTask(t.id);  // also removes the line from the notes
            }
        }
    });
    QObject::connect(m_todoWindow.get(), &TodoWindow::editRequested, m_notepadController.get(),
                     &NotepadController::editTask);
    QObject::connect(m_todoWindow.get(), &TodoWindow::deleteRequested, m_notepadController.get(),
                     &NotepadController::deleteTask);
    QObject::connect(m_todoWindow.get(), &TodoWindow::stayOnTopToggled, [this](bool on) {
        m_settings->settings().todoOnTop = on;
        m_settings->scheduleSave();
    });

    // Window positions/visibility are saved (debounced) whenever they change.
    auto remember = [this] {
        if (!m_quitting) {  // windows disappearing during shutdown aren't user choices
            saveWindowState();
            m_settings->scheduleSave();
        }
    };
    QObject::connect(m_notepad.get(), &NotepadWindow::geometryChanged, remember);
    QObject::connect(m_notepad.get(), &NotepadWindow::visibilityChanged, remember);
    QObject::connect(m_todoWindow.get(), &TodoWindow::geometryChanged, remember);
    QObject::connect(m_todoWindow.get(), &TodoWindow::visibilityChanged, remember);
}

void Application::createBehaviours()
{
    const Settings& s = m_settings->settings();
    m_bubble = std::make_unique<SpeechBubble>();
    m_behaviour = std::make_unique<PetBehaviour>(m_petWindow.get(), m_animator.get(), m_pet.get(),
                                                 m_bubble.get());
    m_behaviour->setStatsProvider([this] { return m_todo->stats(); });
    m_behaviour->setWanderEnabled(s.wander);
    m_behaviour->setChatty(s.chatty);
    m_behaviour->setNapAfterMinutes(s.napAfterMinutes);

    // The bubble follows the pet while it's dragged or walks.
    QObject::connect(m_petWindow.get(), &PetWindow::positionChanged, [this] {
        if (m_bubble->isVisible()) {
            m_bubble->moveTo(m_petWindow->headTopGlobal());
        }
    });
    QObject::connect(m_behaviour.get(), &PetBehaviour::walkFinished, [this](const QPoint& p) {
        m_settings->settings().petPosition = p;
        m_settings->scheduleSave();
    });

    // "@18:30" reminders: the pet hops and talks, and Windows shows a notification.
    m_reminders = std::make_unique<ReminderService>(*m_todo);
    m_reminders->restoreFiredKeys(s.firedReminders);
    QObject::connect(m_reminders.get(), &ReminderService::firedKeysChanged, [this] {
        m_settings->settings().firedReminders = m_reminders->firedKeys();
        m_settings->scheduleSave();
    });
    QObject::connect(m_reminders.get(), &ReminderService::reminderDue,
                     [this](const QString& text, const QString& time) {
        m_behaviour->remind(text);
        if (m_tray) {
            m_tray->showMessage(QObject::tr("Reminder - %1").arg(time), text,
                                QSystemTrayIcon::Information, 15000);
        }
    });
}

void Application::createMenus()
{
    // One menu, used both for right-click on the pet and the tray icon.
    m_menu = std::make_unique<QMenu>();
    const Theme& th = Theme::current();
    m_menu->setFont(Theme::uiFont(13));
    m_menu->setStyleSheet(QStringLiteral(
        "QMenu { background:%1; color:%2; border:1px solid %3; border-radius:10px; padding:6px; }"
        "QMenu::item { padding:7px 22px 7px 12px; border-radius:6px; }"
        "QMenu::item:selected { background:%4; color:%5; }"
        "QMenu::separator { height:1px; background:%3; margin:5px 8px; }")
        .arg(th.window.name(), th.text.name(), th.border.name(), th.accentSoft.name(), th.accent.name()));
    m_menu->addAction(QObject::tr("Open notepad"), [this] { openNotepad(); });
    m_menu->addAction(QObject::tr("Show To-Do panel"), [this] { showTodo(); });
    m_menu->addSeparator();

    m_sleepAction = m_menu->addAction(QObject::tr("Sleeping"));
    m_sleepAction->setCheckable(true);
    m_sleepAction->setChecked(m_pet->state() == PetState::Sleeping);
    QObject::connect(m_sleepAction, &QAction::triggered, m_pet.get(), &PetController::setSleeping);
    QObject::connect(m_pet.get(), &PetController::stateChanged, m_sleepAction,
                     [this](PetState st) { m_sleepAction->setChecked(st == PetState::Sleeping); });

    QMenu* chars = m_menu->addMenu(QObject::tr("Choose character"));
    auto* group = new QActionGroup(chars);
    for (int i = 0; i < m_pet->characters().size(); ++i) {
        const CharacterAsset& c = m_pet->characters()[i];
        QAction* a = chars->addAction(QStringLiteral("%1 (%2)").arg(c.name, c.species));
        a->setCheckable(true);
        a->setChecked(i == m_pet->currentIndex());
        group->addAction(a);
        QObject::connect(a, &QAction::triggered, m_pet.get(), [this, i] { m_pet->selectCharacter(i); });
        m_characterActions.push_back(a);
    }
    QObject::connect(m_pet.get(), &PetController::characterChanged, chars,
                     [this](int i) { m_characterActions[i]->setChecked(true); });
    m_menu->addAction(QObject::tr("Next character"), m_pet.get(), &PetController::nextCharacter);

    const int minutes = m_settings->settings().rotationMinutes;
    m_autoRotateAction = m_menu->addAction(QObject::tr("Change character every %1 minutes").arg(minutes));
    m_autoRotateAction->setCheckable(true);
    m_autoRotateAction->setChecked(m_pet->autoRotate());
    QObject::connect(m_autoRotateAction, &QAction::toggled, m_pet.get(), &PetController::setAutoRotate);

    m_menu->addSeparator();
    QAction* walks = m_menu->addAction(QObject::tr("Take little walks"));
    walks->setCheckable(true);
    walks->setChecked(m_settings->settings().wander);
    QObject::connect(walks, &QAction::toggled, [this](bool on) {
        m_behaviour->setWanderEnabled(on);
        m_settings->settings().wander = on;
        m_settings->scheduleSave();
    });
    QAction* chatty = m_menu->addAction(QObject::tr("Speech bubbles"));
    chatty->setCheckable(true);
    chatty->setChecked(m_settings->settings().chatty);
    QObject::connect(chatty, &QAction::toggled, [this](bool on) {
        m_behaviour->setChatty(on);
        m_settings->settings().chatty = on;
        m_settings->scheduleSave();
    });

    m_menu->addSeparator();
    m_menu->addAction(QObject::tr("Open data folder"), [] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(AppPaths::dataDir()));
    });
    m_menu->addAction(QObject::tr("Quit Desktop Pet"), [this] { quit(); });

    QObject::connect(m_petWindow.get(), &PetWindow::contextMenuRequested,
                     [this](const QPoint& pos) { m_menu->popup(pos); });

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        const QString iconPath = CharacterLibrary::findAssetsRoot(m_assetsOverride) + QStringLiteral("/icons/app.svg");
        m_tray = new QSystemTrayIcon(QIcon(iconPath), m_menu.get());
        m_tray->setToolTip(QStringLiteral("Desktop Pet"));
        m_tray->setContextMenu(m_menu.get());
        QObject::connect(m_tray, &QSystemTrayIcon::activated, [this](QSystemTrayIcon::ActivationReason r) {
            if (r == QSystemTrayIcon::Trigger) {
                m_petWindow->show();
                m_petWindow->raise();
            }
        });
        m_tray->show();
    }
}

void Application::restoreWindows()
{
    const Settings& s = m_settings->settings();
    const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();

    // Pet: saved position, or bottom-right corner of the primary screen.
    QPoint petPos = avail.bottomRight() - QPoint(config::kPetWidth + 40, config::kPetHeight + 10);
    if (s.petPosition && isOnScreen(QRect(*s.petPosition, m_petWindow->size()))) {
        petPos = *s.petPosition;
    }
    m_petWindow->move(petPos);
    m_petWindow->show();

    // Panels: saved geometry, or next to the pet.
    auto place = [&](QWidget* w, const WindowState& state, QPoint fallback) {
        if (state.geometry && isOnScreen(*state.geometry)) {
            w->setGeometry(clampToScreen(*state.geometry));
        } else {
            w->setGeometry(clampToScreen(QRect(fallback, w->size())));
        }
        if (state.visible) {
            w->show();
        }
    };
    place(m_todoWindow.get(), s.todo, petPos - QPoint(m_todoWindow->width() + 10, m_todoWindow->height() + 40 - config::kPetHeight));
    place(m_notepad.get(), s.notepad, petPos - QPoint(m_notepad->width() + m_todoWindow->width() + 20, m_notepad->height() + 40 - config::kPetHeight));
}

void Application::saveWindowState()
{
    if (!m_notepad || !m_todoWindow) {
        return;
    }
    Settings& s = m_settings->settings();
    s.notepad = {m_notepad->geometry(), m_notepad->isVisible()};
    s.todo = {m_todoWindow->geometry(), m_todoWindow->isVisible()};
    s.petPosition = m_petWindow->pos();
}

void Application::openNotepad()
{
    // Tapping the pet brings up both floating windows: notes and their tasks.
    showTodo();
    m_notepad->show();
    m_notepad->raise();
    m_notepad->activateWindow();
}

void Application::showTodo()
{
    m_todoWindow->show();
    m_todoWindow->raise();
}

void Application::notify(const QString& message)
{
    if (m_tray) {
        m_tray->showMessage(QStringLiteral("Desktop Pet"), message, QSystemTrayIcon::Warning, 8000);
    } else {
        QMessageBox::warning(nullptr, QStringLiteral("Desktop Pet"), message);
    }
}

void Application::quit()
{
    // Quits THIS app only. Nothing here touches Windows power state.
    //
    // Note: QApplication::quit() would first try to close every window, and
    // our notepad/To-Do windows refuse to close (they hide instead), which
    // would cancel the quit. exit(0) leaves the event loop unconditionally;
    // aboutToQuit still fires, so everything is saved.
    qInfo() << "Quit requested";
    saveWindowState();
    m_quitting = true;
    QCoreApplication::exit(0);
}

}  // namespace desktoppet
