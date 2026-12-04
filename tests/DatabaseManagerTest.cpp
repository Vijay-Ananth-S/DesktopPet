#include "storage/DatabaseManager.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>

using namespace desktoppet;
namespace fs = std::filesystem;

namespace {

class DatabaseManagerTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        dir = fs::temp_directory_path()
            / ("desktoppet_test_" + std::string(::testing::UnitTest::GetInstance()->current_test_info()->name()));
        fs::remove_all(dir);
        fs::create_directories(dir);
        path = (dir / "notes.db").string();
    }
    void TearDown() override { fs::remove_all(dir); }

    fs::path dir;
    std::string path;
};

}  // namespace

TEST_F(DatabaseManagerTest, CreatesAndPersistsNotesAndTasks)
{
    TaskId id = 0;
    {
        DatabaseManager db;
        ASSERT_TRUE(db.open(path).ok);
        db.saveNote("Buy milk\nCall mum");
        Task t;
        t.text = "Buy milk";
        id = db.insertTask(t);
        ASSERT_GT(id, 0);
        t.id = id;
        t.completed = true;
        db.updateTask(t);
    }
    // Simulate an app restart.
    DatabaseManager db;
    const OpenResult r = db.open(path);
    ASSERT_TRUE(r.ok);
    EXPECT_FALSE(r.recoveredFromCorruption);
    EXPECT_EQ(db.loadNote(), "Buy milk\nCall mum");
    const auto tasks = db.loadTasks();
    ASSERT_EQ(tasks.size(), 1u);
    EXPECT_EQ(tasks[0].id, id);
    EXPECT_TRUE(tasks[0].completed);
}

TEST_F(DatabaseManagerTest, DeleteTask)
{
    DatabaseManager db;
    ASSERT_TRUE(db.open(path).ok);
    Task t;
    t.text = "x";
    const TaskId id = db.insertTask(t);
    db.deleteTask(id);
    EXPECT_TRUE(db.loadTasks().empty());
}

TEST_F(DatabaseManagerTest, RolledBackTransactionLeavesNoTrace)
{
    DatabaseManager db;
    ASSERT_TRUE(db.open(path).ok);
    {
        DatabaseManager::Transaction tx(db);
        Task t;
        t.text = "temp";
        db.insertTask(t);
        // no commit -> rollback in destructor
    }
    EXPECT_TRUE(db.loadTasks().empty());
}

TEST_F(DatabaseManagerTest, CorruptFileIsKeptAsideAndReplaced)
{
    {
        std::ofstream junk(path, std::ios::binary);
        junk << "this is definitely not a sqlite database, just some garbage bytes......";
    }
    DatabaseManager db;
    const OpenResult r = db.open(path);
    ASSERT_TRUE(r.ok);
    EXPECT_TRUE(r.recoveredFromCorruption);
    EXPECT_FALSE(r.inMemoryFallback);
    bool backupFound = false;
    for (const auto& e : fs::directory_iterator(dir)) {
        backupFound |= e.path().filename().string().rfind("notes.db.corrupt-", 0) == 0;
    }
    EXPECT_TRUE(backupFound);
    EXPECT_EQ(db.loadNote(), "");
}

TEST_F(DatabaseManagerTest, UnusablePathFallsBackToMemory)
{
    // A directory where the file should be: SQLite cannot open it.
    fs::create_directories(path);
    DatabaseManager db;
    const OpenResult r = db.open(path);
    ASSERT_TRUE(r.ok);
    EXPECT_TRUE(r.inMemoryFallback);
    db.saveNote("still works");
    EXPECT_EQ(db.loadNote(), "still works");
}
