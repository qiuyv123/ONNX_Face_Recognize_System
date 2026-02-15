#include "Inference.h"
#include <opencv2/opencv.hpp>
#include <vector>
std::vector<SCRFD::FaceInfo> ModelRunner::SCRFD_get_face(cv::Mat &frame) {

  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/Quantization/det_500m_int8.onnx";

  if (!(std::filesystem::exists(model_path))) {
    spdlog::error("模型文件不存在: {}", model_path);
  }

  SCRFD scrfd("scrfd", model_path);

  std::vector<Ort::Value> output_tensors = scrfd.RunInference(frame, 640, 640);

  std::vector<SCRFD::FaceInfo> persons =
      scrfd.PostProcess(output_tensors, 0.5f, 0.4f);

  std::vector<SCRFD::FaceInfo> selected_persons;

  scrfd.perform_nms(persons, selected_persons);
  return selected_persons;
}

bool ModelRunner::liveness_detect(cv::Mat &frame, float score) {

  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/2.7_80x80_MiniFASNetV2.onnx";

  MiniFASNetV2 minifast("liveness_det", model_path);

  std::vector<Ort::Value> output_tensor = minifast.RunInference(frame);

  MiniFASNetV2::Liveness_result result = minifast.Postprocess(output_tensor);

  spdlog::info("the score is {}", result.score);

  if (result.score > score)
    return true;
  else
    return false;
}

std::vector<std::vector<cv::Point2f>>
ModelRunner::get_face_featurepoint(cv::Mat &frame, SCRFD::FaceInfo &face) {
  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/buffalo_s/2d106det.onnx";

  FeatureDet detect_f("features_detect", model_path);

  std::vector<Ort::Value> output_tensor = detect_f.RunInference(frame, face);

  std::vector<std::vector<cv::Point2f>> landmarks =
      detect_f.Postprocess(output_tensor);

  return landmarks;
}

void ModelRunner::draw_on(
    cv::Mat &image, const std::vector<SCRFD::FaceInfo> &faces,
    const std::vector<std::vector<cv::Point2f>> &landmarks_list) {
  // 遍历每一个检测到的人脸
  for (size_t i = 0; i < faces.size(); ++i) {
    const auto &face = faces[i];

    // 参数：图片，矩形，颜色(BGR:绿色)，线宽，线型
    cv::rectangle(image, face.rect, cv::Scalar(0, 255, 0), 2, cv::LINE_8);

    // --- 2. 绘制置信度 (Score) ---
    std::string label = cv::format("%.2f", face.score);
    int baseLine = 0;
    cv::Size labelSize =
        cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, &baseLine);

    // 写字 (白色)
    cv::putText(image, label, cv::Point(face.rect.x), cv::FONT_HERSHEY_SIMPLEX,
                0.5, cv::Scalar(255, 255, 0), 1);

    // --- 3. 绘制关键点 (Landmarks) ---
    // 注意：要检查 landmarks_list 是否包含了当前人脸的关键点
    if (i < landmarks_list.size()) {
      const auto &landmarks = landmarks_list[i];
      for (const auto &point : landmarks) {
        // 参数：图片，圆心，半径，颜色(BGR:红色)，填充(-1)
        cv::circle(image, point, 2, cv::Scalar(0, 0, 255), -1);
      }
    }
  }
}