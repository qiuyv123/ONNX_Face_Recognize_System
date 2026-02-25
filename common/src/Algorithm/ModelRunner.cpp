#include "Inference.h"

#include <opencv2/opencv.hpp>
#include <vector>
rerference_points refer_points;

std::vector<SCRFD::FaceInfo> ModelRunner::SCRFD_get_face(cv::Mat &frame) {

  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/Quantization/det_500m_int8.onnx";

  if (!(std::filesystem::exists(model_path))) {
    spdlog::error("模型文件不存在: {}", model_path);
  }

  static SCRFD scrfd("scrfd", model_path);

  std::vector<Ort::Value> output_tensors = scrfd.RunInference(frame, 640, 640);

  std::vector<SCRFD::FaceInfo> persons =
      scrfd.PostProcess(output_tensors, 0.5f, 0.4f);

  std::vector<SCRFD::FaceInfo> selected_persons;

  scrfd.perform_nms(persons, selected_persons);
  return selected_persons;
}

bool ModelRunner::liveness_detect(cv::Mat &frame, float Expectedscore) {

  std::string model_path = "D:/A_Qtprogram/Face_reco/models/Quantization/"
                           "2.7_80x80_MiniFASNetV2_int8.onnx";

  spdlog::info("MiniFast : The frame size {} x {}", frame.cols, frame.rows);
  static MiniFASNetV2 minifast("liveness_det", model_path);

  std::vector<Ort::Value> output_tensor = minifast.RunInference(frame);

  static MiniFASNetV2::Liveness_result result =
      minifast.Postprocess(output_tensor);

  spdlog::info("the score is {}", result.score);

  if (result.score > Expectedscore)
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

std::vector<float> ModelRunner::w600k_get_feature(cv::Mat frame,
                                                  SCRFD::FaceInfo face) {
  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/Quantization/w600k_mbf_int8.onnx";

  ExtractFeature w600k("feature", model_path);

  cv::Mat aligned_face = w600k.AlignFace(frame, face.landmarks,
                                         refer_points.align_reference_point);

  std::vector<Ort::Value> output_tensor = w600k.RunInference(aligned_face);

  std::vector<float> features = w600k.Feature_vector(output_tensor);

  return features;
}

FaceVector ModelRunner::ExtractUserFeature(cv::Mat frame, int id,
                                           std::string name,
                                           SCRFD::FaceInfo face) {
  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/Quantization/w600k_mbf_int8.onnx";

  ExtractFeature w600k("feature", model_path);

  cv::Mat aligned_face = w600k.AlignFace(frame, face.landmarks,
                                         refer_points.align_reference_point);

  std::vector<Ort::Value> output_tensor = w600k.RunInference(aligned_face);

  FaceVector Userfeature = w600k.Postprocess(output_tensor);

  Userfeature.SetAttribute(id, name);

  return Userfeature;
}

bool ModelRunner::reco_result(cv::Mat &frame, cv::Mat current_frame) {
  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/Quantization/w600k_mbf_int8.onnx";

  if (!(std::filesystem::exists(model_path))) {
    spdlog::error("模型文件不存在: {}", model_path);
  }

  static ExtractFeature w600k("w600k", model_path);

  float src_points[5][2] = {
      {38.2946f, 51.6963f}, // 左眼
      {73.5318f, 51.5014f}, // 右眼
      {56.0252f, 71.7366f}, // 鼻尖
      {41.5493f, 92.3655f}, // 左嘴角
      {70.7299f, 92.2041f}  // 右嘴角
  };

  if (frame.empty() || current_frame.empty()) {

    spdlog::error("Read TARGET picture FAILED!");
  } else {
    spdlog::info("Read picture success!");
  }

  SCRFD::FaceInfo face = ModelRunner::SCRFD_get_face(frame)[0];
  SCRFD::FaceInfo current_face =
      ModelRunner::SCRFD_get_face(current_frame)[0]; // 获取人脸

  cv::Mat aligned_face_1 = w600k.AlignFace(frame, face.landmarks, src_points);
  cv::Mat aligned_face_2 =
      w600k.AlignFace(current_frame, current_face.landmarks,
                      src_points); // 进行放射变换

  std::vector<Ort::Value> output_regist_tensor =
      w600k.RunInference(aligned_face_1);

  std::vector<Ort::Value> output_current_tensor =
      w600k.RunInference(aligned_face_2);

  FaceVector target_vector;
  FaceVector current_vector;
  target_vector = w600k.Postprocess(output_regist_tensor);
  current_vector = w600k.Postprocess(output_current_tensor);

  float score = w600k.CalculateSimilarity(target_vector.feature_vector,
                                          current_vector.feature_vector);

  spdlog::info("Similarity Score: {}", score);

  return w600k.CheckEqual(score, w600k.target_score);
};

void ModelRunner::StartInference(ThreadCapture *cap) {
  cv::Mat frame;
  cap->_frame_queue.try_pop(frame);
  if (frame.empty()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    spdlog::warn("ModelRunner: The frame is empty!");
    return;
  }
  bool is_get_frame = cap->_frame_queue.try_pop(frame);

  if (is_get_frame) {
    spdlog::info("Success get frame from Camera {}", cap->_camera.name);
  } else {
    spdlog::info("Failed to get frame from Camera {}", cap->_camera.name);
  }

  spdlog::info("The frame size {} x {}", frame.cols, frame.rows);

  std::vector<SCRFD::FaceInfo> faces = SCRFD_get_face(frame);

  bool is_real_person = liveness_detect(frame, 0.5);

  if (is_real_person) {
    for (const auto &face : faces) {
      // 1. 画框 (绿色)
      cv::rectangle(frame, face.rect, cv::Scalar(0, 255, 0), 2);

      // 2. 画置信度 (红色文字)
      std::string score_text = cv::format("%.2f", face.score);
      cv::putText(frame, score_text, cv::Point(face.rect.x, face.rect.y - 5),
                  cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 2);
    }

    cap->_frame_queue.push(frame.clone());
  } else {
    spdlog::warn("Fake Face on Cam {}", cap->_camera.id);
  }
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