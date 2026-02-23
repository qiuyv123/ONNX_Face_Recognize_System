#include "Inference.h"
#include "sqlite3.h"

class FaceVectorSQLite {
  class FaceDatabaseSQLite {
  public:
    FaceDatabaseSQLite();
    ~FaceDatabaseSQLite();

    // 初始化数据库（创建表等）
    bool init(const std::string &db_path);

    // 增删改查
    bool insert_record(const FaceVector &feature);
    bool update_record(const int &user_id, const FaceVector &feature);
    bool delete_record(const int &user_id);

    // 查询
    FaceVector query_by_id(const std::string &user_id);
    std::vector<FaceVector> query_all();
    std::vector<FaceVector> query_by_department(const std::string &dept);

    // 获取统计信息
    size_t get_face_count();

    // 关闭数据库
    void close();

  private:
    sqlite3 *m_db = nullptr;

    // 辅助函数
    bool exec_sql(const std::string &sql,
                  const std::vector<std::string> &params = {});

    // 回调函数（用于查询）
    static int query_callback(void *data, int argc, char **argv,
                              char **col_names);
  };
};