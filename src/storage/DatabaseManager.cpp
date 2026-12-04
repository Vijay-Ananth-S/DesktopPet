#include "DatabaseManager.h"

#include <sqlite3.h>

#include <chrono>
#include <ctime>
#include <cstdio>
#include <filesystem>

namespace desktoppet {

namespace fs = std::filesystem;

namespace {

std::int64_t nowSeconds()
{
    using namespace std::chrono;
    return duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
}

std::string timestampSuffix()
{
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y%m%d-%H%M%S", &tm);
    return buf;
}

// Tiny RAII wrapper so every prepared statement is always finalized.
class Statement {
public:
    Statement(sqlite3* db, const char* sql) { sqlite3_prepare_v2(db, sql, -1, &m_stmt, nullptr); }
    ~Statement() { sqlite3_finalize(m_stmt); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    bool valid() const { return m_stmt != nullptr; }
    void bind(int i, std::int64_t v) { sqlite3_bind_int64(m_stmt, i, v); }
    void bind(int i, const std::string& v)
    {
        sqlite3_bind_text(m_stmt, i, v.c_str(), int(v.size()), SQLITE_TRANSIENT);
    }
    int step() { return sqlite3_step(m_stmt); }
    std::int64_t i64(int col) { return sqlite3_column_int64(m_stmt, col); }
    std::string text(int col)
    {
        const auto* p = reinterpret_cast<const char*>(sqlite3_column_text(m_stmt, col));
        return p ? std::string(p, std::size_t(sqlite3_column_bytes(m_stmt, col))) : std::string();
    }

private:
    sqlite3_stmt* m_stmt = nullptr;
};

}  // namespace

DatabaseManager::~DatabaseManager()
{
    close();
}

OpenResult DatabaseManager::open(const std::string& path)
{
    OpenResult result;
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);

    if (openFile(path) && isHealthy() && migrate()) {
        result.ok = true;
        return result;
    }

    // Something is wrong with the file. Keep it aside instead of deleting it.
    close();
    if (fs::is_regular_file(path, ec)) {
        const std::string backup = path + ".corrupt-" + timestampSuffix();
        fs::rename(path, backup, ec);
        fs::remove(path + "-wal", ec);
        fs::remove(path + "-shm", ec);
        if (!ec && openFile(path) && isHealthy() && migrate()) {
            result.ok = true;
            result.recoveredFromCorruption = true;
            result.message = "The notes database was damaged. It was saved as " + backup
                + " and a new, empty database was created.";
            return result;
        }
        close();
    }

    // Last resort: keep the app usable, but nothing will be saved to disk.
    if (openFile(":memory:") && migrate()) {
        result.ok = true;
        result.inMemoryFallback = true;
        result.message = "Could not open " + path + " (" + m_lastError
            + "). Notes will not be saved this session.";
    } else {
        result.message = "SQLite is unavailable: " + m_lastError;
    }
    return result;
}

bool DatabaseManager::openFile(const std::string& path)
{
    if (sqlite3_open_v2(path.c_str(), &m_db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr)
        != SQLITE_OK) {
        m_lastError = m_db ? sqlite3_errmsg(m_db) : "out of memory";
        close();
        return false;
    }
    sqlite3_busy_timeout(m_db, 2000);
    // WAL journaling: crash-safe and fast for many small writes.
    exec("PRAGMA journal_mode=WAL;");
    exec("PRAGMA synchronous=NORMAL;");
    exec("PRAGMA foreign_keys=ON;");
    return true;
}

bool DatabaseManager::isHealthy()
{
    Statement st(m_db, "PRAGMA quick_check;");
    if (!st.valid() || st.step() != SQLITE_ROW) {
        m_lastError = sqlite3_errmsg(m_db);
        return false;
    }
    return st.text(0) == "ok";
}

bool DatabaseManager::migrate()
{
    int version = 0;
    {
        Statement st(m_db, "PRAGMA user_version;");
        if (st.valid() && st.step() == SQLITE_ROW) {
            version = int(st.i64(0));
        }
    }
    if (version > kSchemaVersion) {
        // A newer app version created this file. Leave it untouched.
        m_lastError = "database was created by a newer version of Desktop Pet";
        return false;
    }
    if (version < 1) {
        const bool ok = exec("BEGIN;")
            && exec("CREATE TABLE IF NOT EXISTS notes ("
                    "  id INTEGER PRIMARY KEY,"
                    "  content TEXT NOT NULL DEFAULT '',"
                    "  updated_at INTEGER NOT NULL DEFAULT 0);")
            && exec("CREATE TABLE IF NOT EXISTS tasks ("
                    "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "  note_id INTEGER NOT NULL DEFAULT 1 REFERENCES notes(id) ON DELETE CASCADE,"
                    "  text TEXT NOT NULL,"
                    "  completed INTEGER NOT NULL DEFAULT 0,"
                    "  position INTEGER NOT NULL DEFAULT 0,"
                    "  created_at INTEGER NOT NULL DEFAULT 0,"
                    "  updated_at INTEGER NOT NULL DEFAULT 0);")
            && exec("CREATE INDEX IF NOT EXISTS idx_tasks_note ON tasks(note_id, position);")
            && exec("INSERT OR IGNORE INTO notes(id, content, updated_at) VALUES (1, '', 0);")
            && exec("PRAGMA user_version = 1;")
            && exec("COMMIT;");
        if (!ok) {
            exec("ROLLBACK;");
            return false;
        }
    }
    // Future: if (version < 2) { ALTER TABLE tasks ADD COLUMN due_at ...; user_version = 2 }
    return true;
}

bool DatabaseManager::exec(const char* sql)
{
    if (!m_db) {
        return false;
    }
    char* err = nullptr;
    if (sqlite3_exec(m_db, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        m_lastError = err ? err : "unknown SQLite error";
        sqlite3_free(err);
        return false;
    }
    return true;
}

void DatabaseManager::close()
{
    if (m_db) {
        sqlite3_close_v2(m_db);
        m_db = nullptr;
    }
}

std::string DatabaseManager::loadNote()
{
    Statement st(m_db, "SELECT content FROM notes WHERE id = 1;");
    return st.valid() && st.step() == SQLITE_ROW ? st.text(0) : std::string();
}

void DatabaseManager::saveNote(const std::string& content)
{
    Statement st(m_db, "INSERT INTO notes(id, content, updated_at) VALUES (1, ?1, ?2) "
                       "ON CONFLICT(id) DO UPDATE SET content = ?1, updated_at = ?2;");
    st.bind(1, content);
    st.bind(2, nowSeconds());
    st.step();
}

std::vector<Task> DatabaseManager::loadTasks()
{
    std::vector<Task> tasks;
    Statement st(m_db, "SELECT id, text, completed, position, created_at, updated_at "
                       "FROM tasks WHERE note_id = 1 ORDER BY position, id;");
    while (st.valid() && st.step() == SQLITE_ROW) {
        Task t;
        t.id = st.i64(0);
        t.text = st.text(1);
        t.completed = st.i64(2) != 0;
        t.position = int(st.i64(3));
        t.createdAt = st.i64(4);
        t.updatedAt = st.i64(5);
        tasks.push_back(std::move(t));
    }
    return tasks;
}

TaskId DatabaseManager::insertTask(const Task& task)
{
    Statement st(m_db, "INSERT INTO tasks(note_id, text, completed, position, created_at, updated_at) "
                       "VALUES (1, ?1, ?2, ?3, ?4, ?5);");
    st.bind(1, task.text);
    st.bind(2, std::int64_t(task.completed));
    st.bind(3, std::int64_t(task.position));
    st.bind(4, task.createdAt);
    st.bind(5, task.updatedAt);
    if (st.step() != SQLITE_DONE) {
        m_lastError = sqlite3_errmsg(m_db);
        return 0;
    }
    return sqlite3_last_insert_rowid(m_db);
}

void DatabaseManager::updateTask(const Task& task)
{
    Statement st(m_db, "UPDATE tasks SET text = ?1, completed = ?2, position = ?3, updated_at = ?4 "
                       "WHERE id = ?5;");
    st.bind(1, task.text);
    st.bind(2, std::int64_t(task.completed));
    st.bind(3, std::int64_t(task.position));
    st.bind(4, task.updatedAt);
    st.bind(5, task.id);
    st.step();
}

void DatabaseManager::deleteTask(TaskId id)
{
    Statement st(m_db, "DELETE FROM tasks WHERE id = ?1;");
    st.bind(1, id);
    st.step();
}

DatabaseManager::Transaction::Transaction(DatabaseManager& db)
    : m_db(db)
{
    m_db.exec("BEGIN;");
}

DatabaseManager::Transaction::~Transaction()
{
    if (!m_done) {
        m_db.exec("ROLLBACK;");
    }
}

void DatabaseManager::Transaction::commit()
{
    m_db.exec("COMMIT;");
    m_done = true;
}

}  // namespace desktoppet
