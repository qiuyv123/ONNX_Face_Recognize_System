#include "Camera.h"
#include "Inference.h"
#include "VideoStreamCreater.h"

#include "FaceUploader.h"
#include "httplib.h" // 引入你的头文件
#include "opencv2/imgcodecs.hpp"
#include "opencv2/opencv.hpp"
#include "spdlog/spdlog.h"
#include "gtest/gtest.h"

TEST(Web, http_post) {

  // 1. 创建客户端对象，目标是本机的 5000 端口
  httplib::Client cli("http://localhost:8000");

  // 2. 准备要发送的 JSON 字符串 (这里手动拼一个简单的，后续你可以用
  // nlohmann/json 库)
  std::string json_data =
      R"({"name": "张三", "score": 98.5, "action": "face_upload"})";

  // 3. 发送 POST 请求
  // 参数：(路径, 数据, Content-Type)
  if (auto res = cli.Post("/upload", json_data, "application/json")) {
    // 请求成功发送，并且服务器给了响应
    if (res->status == 200) {
      spdlog::info("success!");
    } else {
      spdlog::error("Fail to connect");
    }
  } else {
    // 请求根本没发出去（比如 Python 没启动，或者端口写错了）
    auto err = res.error();
  }
}

TEST(Web, Face_post) {
  cv::Mat img = cv::imread("D:/A_Qtprogram/Face_reco/test/picture/HG.png");
  ModelRunner::Init();
  std::vector<SCRFD::FaceInfo> faceinfo = ModelRunner::SCRFD_get_face(img);

  FaceVector facevector =
      ModelRunner::ExtractUserFeature(img, 1, "qiuyv", faceinfo[0]);

  FaceUploader uploader;

  uploader.configure("localhost", 8000, "", false);

  if (uploader.upload_single(facevector)) {
    spdlog::info("Upload success");
  } else {
    spdlog::error("Upload failed");
  }
}

TEST(Web, _post) {
  cv::Mat img = cv::imread("D:/A_Qtprogram/Face_reco/test/picture/HG.png");
while(1){cv::imshow(img);
  cv::waitkey(1);}
  

  ModelRunner::Init();
  std::vector<SCRFD::FaceInfo> faceinfo = ModelRunner::SCRFD_get_face(img);

  FaceVector facevector =
      ModelRunner::ExtractUserFeature(img, 60, "huge", faceinfo[0]);

  FaceUploader uploader;

  uploader.configure("localhost", 8000, "", false);

  if (uploader.upload_single(facevector)) {
    spdlog::info("Upload success");
  } else {
    spdlog::error("Upload failed");
  }
}