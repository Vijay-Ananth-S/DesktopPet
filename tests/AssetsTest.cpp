// Checks the shipped character assets: at least five characters, every frame
// is a valid SVG, and eye data exists for eye tracking.
#include "pet/CharacterLibrary.h"

#include <QGuiApplication>
#include <QSet>

#include <gtest/gtest.h>

using namespace desktoppet;

TEST(Assets, AtLeastFiveValidCharacters)
{
    QStringList errors;
    const auto chars = CharacterLibrary::loadAll(QStringLiteral(DESKTOPPET_TEST_ASSETS), &errors);
    EXPECT_TRUE(errors.isEmpty()) << errors.join('\n').toStdString();
    ASSERT_GE(chars.size(), 5);

    QSet<QString> ids;
    for (const CharacterAsset& c : chars) {
        EXPECT_FALSE(c.name.isEmpty());
        EXPECT_EQ(c.eyeCenters.size(), 2) << c.id.toStdString();
        EXPECT_TRUE(c.irisColor.isValid());
        EXPECT_LT(c.irisRadius, c.eyeWhiteRadii.width()) << "iris must fit inside the eye";
        EXPECT_GT(c.tailWagHz, 0.0);
        ids.insert(c.id);
    }
    EXPECT_EQ(ids.size(), chars.size()) << "character ids must be unique";
}

TEST(Assets, SortedByOrder)
{
    const auto chars = CharacterLibrary::loadAll(QStringLiteral(DESKTOPPET_TEST_ASSETS));
    for (int i = 1; i < chars.size(); ++i) {
        EXPECT_LE(chars[i - 1].order, chars[i].order);
    }
}

int main(int argc, char** argv)
{
    // One QGuiApplication for all Qt tests (QT_QPA_PLATFORM=offscreen in CTest).
    QGuiApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
