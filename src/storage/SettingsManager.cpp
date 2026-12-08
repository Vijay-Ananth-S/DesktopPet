#include "SettingsManager.h"

#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace desktoppet {

namespace {

constexpr int kSettingsVersion = 1;

QJsonObject rectToJson(const QRect& r)
{
    return {{"x", r.x()}, {"y", r.y()}, {"w", r.width()}, {"h", r.height()}};
}

std::optional<QRect> rectFromJson(const QJsonValue& v)
{
    if (!v.isObject()) {
        return std::nullopt;
    }
    const QJsonObject o = v.toObject();
    QRect r(o.value("x").toInt(), o.value("y").toInt(), o.value("w").toInt(), o.value("h").toInt());
    return r.isValid() ? std::optional<QRect>(r) : std::nullopt;
}

QJsonObject windowToJson(const WindowState& w)
{
    QJsonObject o{{"visible", w.visible}};
    if (w.geometry) {
        o.insert("geometry", rectToJson(*w.geometry));
    }
    return o;
}

WindowState windowFromJson(const QJsonValue& v, WindowState fallback)
{
    if (!v.isObject()) {
        return fallback;
    }
    const QJsonObject o = v.toObject();
    return {rectFromJson(o.value("geometry")), o.value("visible").toBool(fallback.visible)};
}

}  // namespace

SettingsManager::SettingsManager(QString path, QObject* parent)
    : QObject(parent)
    , m_path(std::move(path))
{
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(500);
    connect(&m_saveTimer, &QTimer::timeout, this, &SettingsManager::saveNow);
}

bool SettingsManager::load()
{
    QFile file(m_path);
    if (!file.exists()) {
        return true;  // first run: defaults
    }
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Cannot read settings" << m_path << "- using defaults";
        return false;
    }
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    file.close();
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        const QString bad = m_path + QStringLiteral(".bad");
        QFile::remove(bad);
        QFile::rename(m_path, bad);
        qWarning() << "settings.json was corrupted; saved as" << bad << "and reset to defaults";
        return false;
    }

    const QJsonObject o = doc.object();
    Settings d;  // defaults
    Settings& s = m_settings;
    s.characterId = o.value("characterId").toString(d.characterId);
    s.autoRotate = o.value("autoRotate").toBool(d.autoRotate);
    s.rotationMinutes = qBound(1, o.value("rotationMinutes").toInt(d.rotationMinutes), 24 * 60);
    s.sleeping = o.value("sleeping").toBool(d.sleeping);
    if (o.value("petPosition").isObject()) {
        const QJsonObject p = o.value("petPosition").toObject();
        s.petPosition = QPoint(p.value("x").toInt(), p.value("y").toInt());
    }
    s.notepad = windowFromJson(o.value("notepad"), d.notepad);
    s.todo = windowFromJson(o.value("todo"), d.todo);
    s.todoOnTop = o.value("todoOnTop").toBool(d.todoOnTop);
    s.wander = o.value("wander").toBool(d.wander);
    s.chatty = o.value("chatty").toBool(d.chatty);
    for (const QJsonValue& v : o.value("firedReminders").toArray()) {
        s.firedReminders << v.toString();
    }
    s.napAfterMinutes = qBound(0, o.value("napAfterMinutes").toInt(d.napAfterMinutes), 24 * 60);
    const QJsonObject keys = o.value("shortcuts").toObject();
    for (auto it = keys.begin(); it != keys.end(); ++it) {
        s.shortcuts.insert(it.key(), it.value().toString());
    }
    return true;
}

void SettingsManager::scheduleSave()
{
    m_saveTimer.start();
}

bool SettingsManager::saveNow()
{
    m_saveTimer.stop();
    const Settings& s = m_settings;
    QJsonObject keys;
    for (auto it = s.shortcuts.begin(); it != s.shortcuts.end(); ++it) {
        keys.insert(it.key(), it.value());
    }
    QJsonObject o{
        {"version", kSettingsVersion},
        {"characterId", s.characterId},
        {"autoRotate", s.autoRotate},
        {"rotationMinutes", s.rotationMinutes},
        {"sleeping", s.sleeping},
        {"notepad", windowToJson(s.notepad)},
        {"todo", windowToJson(s.todo)},
        {"todoOnTop", s.todoOnTop},
        {"wander", s.wander},
        {"chatty", s.chatty},
        {"napAfterMinutes", s.napAfterMinutes},
        {"firedReminders", QJsonArray::fromStringList(s.firedReminders)},
        {"shortcuts", keys},
    };
    if (s.petPosition) {
        o.insert("petPosition", QJsonObject{{"x", s.petPosition->x()}, {"y", s.petPosition->y()}});
    }

    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Cannot write settings" << m_path;
        return false;
    }
    file.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    return file.commit();  // atomic rename
}

}  // namespace desktoppet
