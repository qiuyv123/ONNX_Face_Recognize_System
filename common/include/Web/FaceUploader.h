#pragma once

#include "Inference.h"
#include "VideoStreamCreater.h"
#include "httplib.h"

#include <nlohmann/json.hpp>

struct Userresult {
  Userresult() {}
  Userresult(int id, std::string name) : _id(id), _name(name) {}
  int _id = 0;
  std::string _name = "null";

  void add_data(int id, std::string name) {
    _id = id;
    _name = name;
  }
};

class FaceUploader {

public:
  FaceUploader()
      : _port(80), _use_https(false), _max_retry_times(3),
        _retry_interval_ms(1000), _connect_timeout_ms(5000),
        _read_timeout_ms(10000) {}

  ~FaceUploader() {};

  FaceUploader(const FaceUploader &) = delete;
  FaceUploader &operator=(const FaceUploader &) = delete;

  void configure(const std::string &host, int port,
                 const std::string &base_path = "/api", bool use_https = false);

  bool upload_single(const FaceVector &face);

  bool accept_client_result(ThreadCapture *cap);
  Userresult accept_client_result(FaceVector &face);
  bool execute_with_retry(std::function<bool()> operation);
  bool send_request(const std::string &endpoint, const nlohmann::json &payload);

  void save_pending_to_file(const std::string &filepath);

  void set_auth_token(const std::string &token);

  bool ping_server(); // 测试连接
  bool is_client_available() const;

private:
  std::unique_ptr<httplib::Client> _client;
  std::string _host;
  int _port;
  std::string _base_path;
  bool _use_https;
  std::string _auth_token;

  FaceVector check_who;
  nlohmann::json _response_json;

  int _max_retry_times;
  int _retry_interval_ms;
  int _connect_timeout_ms;
  int _read_timeout_ms;

  std::string build_full_url(const std::string &endpoint);
  nlohmann::json face_to_json(const FaceVector &face);
  std::vector<FaceVector> json_to_faces(const nlohmann::json &json_face);
};
