#include "Inference.h"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/opencv.hpp"
#include "gtest/gtest.h"
#include <filesystem>

namespace fs = std::filesystem;

TEST(SCRFDTest, inference) {
  std::string test_picture_path =
      "D:/A_Qtprogram/Face_reco/test/picture/IMG_202404018690_389x566.jpg";

  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/buffalo_s/det_500m.onnx";
  ASSERT_TRUE(fs::exists(model_path)) << "模型文件不存在: " << model_path;

  SCRFD scrfd("scrfd", model_path);

  cv::Mat test_png = cv::imread(test_picture_path);

  std::vector<Ort::Value> output_tensors =
      scrfd.RunInference(test_png, 640, 640);

  ASSERT_TRUE(fs::exists(test_picture_path))
      << "图片文件不存在: " << model_path;

  std::vector<SCRFD::FaceInfo> persons =
      scrfd.PostProcess(output_tensors, 0.5f, 0.4f);

  std::vector<SCRFD::FaceInfo> selected_persons;

  scrfd.perform_nms(persons, selected_persons);

  for (auto each_result : selected_persons) {
    cv::rectangle(test_png, cv::Rect(each_result.rect), cv::Scalar(0, 255, 0),
                  2);
    std::cout << each_result.score << std::endl;
  }

  cv::namedWindow("SCRFD result", cv::WINDOW_AUTOSIZE);
  cv::imshow("SCRFD result", test_png);
  cv::waitKey(0);
}

TEST(LivenessTest, inference) {
  std::string test_picture_path =
      "D:/A_Qtprogram/Face_reco/test/picture/IMG_202404018690_389x566.jpg";

  cv::Mat frame = cv::imread(test_picture_path);

  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/2.7_80x80_MiniFASNetV2.onnx";
  ASSERT_TRUE(fs::exists(model_path)) << "模型文件不存在: " << model_path;

  MiniFASNetV2 minifast("liveness_det", model_path);

  std::vector<Ort::Value> output_tensor = minifast.RunInference(frame);

  MiniFASNetV2::Liveness_result result = minifast.Postprocess(output_tensor);
  cv::Point org(50, 50);

  std::string text = "Score: " + std::to_string(result.score).substr(0, 4);

  cv::putText(frame, text, org, cv::FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2);

  cv::namedWindow("MiniFASTNetV2 result", cv::WINDOW_AUTOSIZE);
  cv::imshow("MiniFASTNetV2 result", frame);
  cv::waitKey(0);
}

TEST(FeaturesTest, inference) {
  std::string test_picture_path =
      "D:/A_Qtprogram/Face_reco/test/picture/IMG_202404018690_389x566.jpg";

  cv::Mat frame = cv::imread(test_picture_path);
  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/buffalo_s/2d106det.onnx";
  ASSERT_TRUE(fs::exists(model_path)) << "模型文件不存在: " << model_path;

  FeatureDet detect_f("features_detect", model_path);

  SCRFD::FaceInfo face = RunModel::SCRFD_get_face(frame)[0];

  std::vector<Ort::Value> output_tensor = detect_f.RunInference(frame, face);

  std::vector<std::vector<cv::Point2f>> landmarks =
      detect_f.Postprocess(output_tensor);

  for (const auto &face : landmarks) {
    // 遍历 106 个点
    for (const auto &point : face) {
      // 画实心小圆点：图片, 坐标, 半径, 颜色(BGR), 实心
      cv::circle(frame, point, 1, cv::Scalar(0, 255, 0), -1);

      // cv::circle(frame, face[86], 3, cv::Scalar(0, 0, 255), -1);
    }
  }

  cv::imshow("106 Landmarks", frame);
  cv::waitKey(0);
}