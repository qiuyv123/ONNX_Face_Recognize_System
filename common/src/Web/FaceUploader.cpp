#include "FaceUploader.h"
#include <filesystem>

namespace fs = std::filesystem;

void FaceUploader::configure(const std::string &host, int port,
                             const std::string &base_path, bool use_https) {
  _host = host;
  _port = port;
  _base_path = base_path;
  _use_https = use_https;

  if (_use_https) {
#ifdef CPPHTTPLIB_OPENSSL_SUPPORT
    m_client = std::make_unique<httplib::SSLClient>(host, port);
#else
    spdlog::error("HTTPS requires CPPHTTPLIB_OPENSSL_SUPPORT");
    return;
#endif
  } else {
    _client = std::make_unique<httplib::Client>(host, port);
  }

  _client->set_connection_timeout(_connect_timeout_ms, _read_timeout_ms);

  _client->set_read_timeout(_read_timeout_ms);

  spdlog::info("FaceUploader configured: {}://{}:{}{}",
               _use_https ? "https" : "http", host, port, base_path);
}

bool FaceUploader::execute_with_retry(std::function<bool()> operation) {
  int attempt = 0;

  while (attempt < _max_retry_times) {
    if (operation()) {
      return true;
    }

    attempt++;
    if (attempt < _max_retry_times) {
      spdlog::warn("Retry {}/{} after {}ms", attempt, _max_retry_times,
                   _retry_interval_ms);
      std::this_thread::sleep_for(
          std::chrono::milliseconds(_retry_interval_ms));
    }
  }

  spdlog::error("Operation failed after {} attempts", _max_retry_times);
  return false;
}

bool FaceUploader::send_request(const std::string &endpoint,
                                const nlohmann::json &payload) {
  if (!_client) {
    spdlog::error("Client not initialized");
    return false;
  }
  std::string url = build_full_url(endpoint);
  std::string body = payload.dump();

  httplib::Headers headers = {{"Content-Type", "application/json"},
                              {"Accept", "application/json"}};

  if (!_auth_token.empty()) {
    headers.emplace("Authorization", "Bearer " + _auth_token);
  }

  auto _response_result =
      _client->Post(url.c_str(), headers, body, "application/json");

  if (!_response_result) {
    spdlog::error("Request failed (Network/SSL error): {}",
                  to_string(_response_result.error()));
    return false;
  }

  // 处理响应
  if (_response_result->status >= 200 && _response_result->status < 300) {
    std::string json_string = _response_result->body;
    try {
      _response_json = nlohmann::json::parse(json_string);
    } catch (const nlohmann::json::parse_error &e) {
      spdlog::error("服务器返回的不是合法 JSON: {}, body: {}", e.what(),
                    json_string);
      return false; // 解析失败，算作请求失败
    }

    spdlog::debug("Upload success: {} {}", _response_result->status, url);
    return true;
  } else {
    spdlog::warn("Upload failed: {} {} - {}", _response_result->status, url,
                 _response_result->body);
    return false;
  }
}

bool FaceUploader::ping_server() {
  if (!_client)
    return false;

  auto res = _client->Get(build_full_url("/health").c_str());
  return res && res->status == 200;
}

bool FaceUploader::is_client_available() const { return _client != nullptr; }

bool FaceUploader::upload_single(const FaceVector &face) {
  auto json_payload = face_to_json(face);

  return execute_with_retry(
      [this, json_payload]() { return send_request("/users/", json_payload); });
}

void FaceUploader::set_auth_token(const std::string &token) {
  _auth_token = token;
  spdlog::info("Auth token set");
}

nlohmann::json FaceUploader::face_to_json(const FaceVector &face) {

  return nlohmann::json{
      {"user_id", face._id}, // 如果无法访问私有成员，需要修改结构体或添加友元
      {"name", face._name},
      {"face_vector", face.feature_vector},
      {"upload_time",
       std::chrono::system_clock::to_time_t(std::chrono::system_clock::now())}};
}

std::string FaceUploader::build_full_url(const std::string &endpoint) {
  fs::path base(_base_path);
  fs::path full = base / endpoint; // / 运算符会自动处理路径分隔符
  return full.string();
}

std::vector<FaceVector>
FaceUploader::json_to_faces(const nlohmann::json &json_faces) {

  std::vector<FaceVector> faces;
  for (const auto &item : json_faces) {
    FaceVector face;
    face.SetAttribute(item.value("user_id", 0), item.value("name", ""));
    face.feature_vector = item.value("feature_vector", std::vector<float>{});
    faces.push_back(face);
  }
  return faces;
}

bool FaceUploader::accept_client_result(ThreadCapture *cap) {
  cap->_feature_queue.try_pop(check_who.feature_vector);

  auto check_request_json = face_to_json(check_who);

  bool ruquest_status = execute_with_retry([this, check_request_json]() {
    return send_request("/check", check_request_json);
  });

  try {
    if (ruquest_status) {
      int user_id = _response_json["user_id"];
      std::string name = _response_json["name"];

      spdlog::info("FaceUploader: Recognize success! id : {}, name : {}",
                   user_id, name);
      return true;
    }
  } catch (nlohmann::json::parse_error &e) {

    spdlog::error("FaceUploader: Failed to parse the json!");
    return false;
  }
}

Userresult FaceUploader::accept_client_result(FaceVector &face) {
  Userresult result;
  auto check_request_json = face_to_json(face);
  spdlog::info("check_request_json:{}", check_request_json.dump());

  bool ruquest_status = execute_with_retry([this, check_request_json]() {
    return send_request("/check", check_request_json);
  });

  try {
    if (ruquest_status) {
      spdlog::info("_response_json:{}", _response_json.dump());

      int user_id = _response_json["user_id"];
      std::string name = _response_json["name"];
      result.add_data(user_id, name);

      spdlog::info("FaceUploader: Recognize success! id : {}, name : {}",
                   user_id, name);
      return result;
    }
  } catch (nlohmann::json::parse_error &e) {

    spdlog::error("FaceUploader: Failed to parse the json!");
    return result;
  }
  return result;
}