#include "RecordSQLite.h"

#include "spdlog/spdlog.h"

namespace {
constexpr const char *kCreateHistoryTableSql =
    "CREATE TABLE IF NOT EXISTS recognition_history ("
    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "time TEXT NOT NULL,"
    "camera_id TEXT NOT NULL,"
    "location TEXT NOT NULL,"
    "user_name TEXT NOT NULL,"
    "status TEXT NOT NULL,"
    "score TEXT NOT NULL"
    ");";
}

HistoryDatabaseSQLite::~HistoryDatabaseSQLite() { close(); }

bool HistoryDatabaseSQLite::init(const std::string &db_path) {
  close();

  if (sqlite3_open(db_path.c_str(), &m_db) != SQLITE_OK) {
    spdlog::error("HistoryDatabaseSQLite::init open failed: {}",
                  sqlite3_errmsg(m_db));
    close();
    return false;
  }

  char *error_message = nullptr;
  if (sqlite3_exec(m_db, kCreateHistoryTableSql, nullptr, nullptr,
                   &error_message) != SQLITE_OK) {
    spdlog::error("HistoryDatabaseSQLite::init create table failed: {}",
                  error_message ? error_message : "unknown");
    if (error_message != nullptr) {
      sqlite3_free(error_message);
    }
    close();
    return false;
  }

  return true;
}

bool HistoryDatabaseSQLite::insert_record(
    const RecognitionHistoryRecord &record) {
  if (m_db == nullptr) {
    return false;
  }

  constexpr const char *insert_sql =
      "INSERT INTO recognition_history "
      "(time, camera_id, location, user_name, status, score) "
      "VALUES (?, ?, ?, ?, ?, ?);";

  sqlite3_stmt *stmt = nullptr;
  if (sqlite3_prepare_v2(m_db, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
    spdlog::error("HistoryDatabaseSQLite::insert_record prepare failed: {}",
                  sqlite3_errmsg(m_db));
    return false;
  }

  sqlite3_bind_text(stmt, 1, record.time.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, record.camera_id.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 3, record.location.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 4, record.user_name.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 5, record.status.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 6, record.score.c_str(), -1, SQLITE_TRANSIENT);

  const bool success = sqlite3_step(stmt) == SQLITE_DONE;
  if (!success) {
    spdlog::error("HistoryDatabaseSQLite::insert_record step failed: {}",
                  sqlite3_errmsg(m_db));
  }

  sqlite3_finalize(stmt);
  return success;
}

std::vector<RecognitionHistoryRecord> HistoryDatabaseSQLite::load_records()
    const {
  std::vector<RecognitionHistoryRecord> records;
  if (m_db == nullptr) {
    return records;
  }

  constexpr const char *query_sql =
      "SELECT time, camera_id, location, user_name, status, score "
      "FROM recognition_history ORDER BY id ASC;";

  sqlite3_stmt *stmt = nullptr;
  if (sqlite3_prepare_v2(m_db, query_sql, -1, &stmt, nullptr) != SQLITE_OK) {
    spdlog::error("HistoryDatabaseSQLite::load_records prepare failed: {}",
                  sqlite3_errmsg(m_db));
    return records;
  }

  while (sqlite3_step(stmt) == SQLITE_ROW) {
    RecognitionHistoryRecord record;
    record.time =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
    record.camera_id =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
    record.location =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
    record.user_name =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));
    record.status =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 4));
    record.score =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 5));
    records.push_back(std::move(record));
  }

  sqlite3_finalize(stmt);
  return records;
}

void HistoryDatabaseSQLite::close() {
  if (m_db != nullptr) {
    sqlite3_close(m_db);
    m_db = nullptr;
  }
}
