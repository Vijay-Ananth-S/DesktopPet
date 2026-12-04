#include "storage/SettingsManager.h"

#include <QFile>
#include <QTemporaryDir>

#include <gtest/gtest.h>

using namespace desktoppet;

TEST(SettingsManager, RoundTrip)
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("settings.json"));
    {
        SettingsManager m(path);
        ASSERT_TRUE(m.load());  // missing file = defaults, not an error
        EXPECT_TRUE(m.settings().autoRotate);
        m.settings().characterId = QStringLiteral("dog_02");
        m.settings().autoRotate = false;
        m.settings().sleeping = true;
        m.settings().petPosition = QPoint(120, 340);
        m.settings().todo = {QRect(10, 20, 300, 400), true};
        ASSERT_TRUE(m.saveNow());
    }
    SettingsManager m(path);
    ASSERT_TRUE(m.load());
    EXPECT_EQ(m.settings().characterId, QStringLiteral("dog_02"));
    EXPECT_FALSE(m.settings().autoRotate);
    EXPECT_TRUE(m.settings().sleeping);
    EXPECT_EQ(*m.settings().petPosition, QPoint(120, 340));
    EXPECT_EQ(*m.settings().todo.geometry, QRect(10, 20, 300, 400));
    EXPECT_EQ(m.settings().shortcuts.value(QStringLiteral("showTodo")), QStringLiteral("Ctrl+T"));
}

TEST(SettingsManager, CorruptFileFallsBackToDefaults)
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("settings.json"));
    {
        QFile f(path);
        ASSERT_TRUE(f.open(QIODevice::WriteOnly));
        f.write("{ not json");
    }
    SettingsManager m(path);
    EXPECT_FALSE(m.load());
    EXPECT_TRUE(m.settings().autoRotate);
    EXPECT_TRUE(QFile::exists(path + QStringLiteral(".bad")));
}
