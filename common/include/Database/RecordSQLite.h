#pragma once

#include "sqlite3.h"

#include <string>
#include <vector>

struct RecognitionHistoryRecord {
  std::string time;
  std::string camera_id;
  std::string location;
  std::string user_name;
  std::string status;
  std::string score;
};

class HistoryDatabaseSQLite {
public:
  HistoryDatabaseSQLite() = default;
  ~HistoryDatabaseSQLite();

  bool init(const std::string &db_path);
  bool insert_record(const RecognitionHistoryRecord &record);
  std::vector<RecognitionHistoryRecord> load_records() const;
  void close();

private:
  sqlite3 *m_db = nullptr;
};
