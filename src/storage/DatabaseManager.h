#pragma once

// DatabaseManager.h
// -----------------
// All SQLite access lives here, behind a small C++ API. It uses the official
// SQLite C library directly (no Qt), so it can be unit-tested on its own.
//
// File: %LOCALAPPDATA%\DesktopPet\notes.db
//
// Robustness rules:
//   * Missing file     -> created with the current schema.
//   * Corrupted file   -> renamed to notes.db.corrupt-YYYYMMDD-HHMMSS (never
//                         deleted, so data can be rescued) and a fresh DB is made.
//   * Inaccessible dir -> falls back to an in-memory DB so the app still runs;
//                         the caller warns the user that changes won't persist.
//   * Schema upgrades  -> tracked with PRAGMA user_version; migrations only ever
//                         ADD to the schema, so updating the app keeps old data.

#include "todo/ITaskStore.h"

#include <string>

struct sqlite3;

namespace desktoppet {

struct OpenResult {
    bool ok = false;
    bool recoveredFromCorruption = false;
    bool inMemoryFallback = false;
    std::string message;  // human-readable detail for logs / tray message
};

class DatabaseManager : public ITaskStore {
public:
    static constexpr int kSchemaVersion = 1;

    DatabaseManager() = default;
    ~DatabaseManager() override;
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    OpenResult open(const std::string& path);
    void close();
    bool isOpen() const { return m_db != nullptr; }

    // The notepad's full text (one note in v1; the table allows more later).
    std::string loadNote();
    void saveNote(const std::string& content);

    // ITaskStore
    std::vector<Task> loadTasks() override;
    TaskId insertTask(const Task& task) override;
    void updateTask(const Task& task) override;
    void deleteTask(TaskId id) override;

    // Group many writes into one transaction: faster and all-or-nothing.
    class Transaction {
    public:
        explicit Transaction(DatabaseManager& db);
        ~Transaction();  // rolls back unless commit() was called
        void commit();
    private:
        DatabaseManager& m_db;
        bool m_done = false;
    };

    const std::string& lastError() const { return m_lastError; }

private:
    bool openFile(const std::string& path);
    bool isHealthy();
    bool migrate();
    bool exec(const char* sql);

    sqlite3* m_db = nullptr;
    std::string m_lastError;
};

}  // namespace desktoppet
