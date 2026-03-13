#include "Inference.h"
#include "VideoStreamCreater.h"

#include <opencv2/opencv.hpp>
#include <vector>
rerference_points refer_points;

std::unique_ptr<SCRFD> ModelRunner::_scrfd = nullptr;
std::unique_ptr<MiniFASNetV2> ModelRunner::_minifast = nullptr;
std::unique_ptr<ExtractFeature> ModelRunner::_w600k = nullptr;
bool ModelRunner::_initialized = false;

void ModelRunner::Init() {
  if (_initialized)
    return; // 防止重复初始化

  spdlog::info("Initializing models...");

  std::string scrfd_path =
      "D:/A_Qtprogram/Face_reco/models/Quantization/det_500m_int8.onnx";
  std::string liveness_path = "D:/A_Qtprogram/Face_reco/models/Quantization/"
                              "2.7_80x80_MiniFASNetV2_int8.onnx";

  std::string w600k_path = "D:/A_Qtprogram/Face_reco/models/Quantization/"
                           "w600k_mbf_int8.onnx";

  try {
    // 在主线程中安全初始化
    _scrfd = std::make_unique<SCRFD>("scrfd", scrfd_path);
    _minifast = std::make_unique<MiniFASNetV2>("liveness_det", liveness_path);
    _w600k = std::make_unique<ExtractFeature>("w600k", w600k_path);
    _initialized = true;

    spdlog::info("Models initialized successfully.");
  } catch (const std::exception &e) {
    spdlog::error("Model init failed: {}", e.what());
  }
}

std::vector<SCRFD::FaceInfo> ModelRunner::SCRFD_get_face(cv::Mat &frame) {

  std::vector<Ort::Value> output_tensors =
      _scrfd->RunInference(frame, 640, 640);

  std::vector<SCRFD::FaceInfo> persons =
      _scrfd->PostProcess(output_tensors, 0.5f, 0.4f);

  std::vector<SCRFD::FaceInfo> selected_persons;

  _scrfd->perform_nms(persons, selected_persons);
  return selected_persons;
}

bool ModelRunner::liveness_detect(cv::Mat &frame, float Expectedscore) {

  std::vector<Ort::Value> output_tensor = _minifast->RunInference(frame);

  MiniFASNetV2::Liveness_result result = _minifast->Postprocess(output_tensor);

  // spdlog::info("the score is {}", result.score);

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

  // spdlog::info("ModelRunner : Start get Feature!");
  cv::Mat aligned_face = _w600k->AlignFace(frame(face.rect), face.landmarks,
                                           refer_points.align_reference_point);

  std::vector<Ort::Value> output_tensor = _w600k->RunInference(aligned_face);

  std::vector<float> features = _w600k->Feature_vector(output_tensor);

  return features;
}

FaceVector ModelRunner::ExtractUserFeature(cv::Mat frame, int id,
                                           std::string name,
                                           SCRFD::FaceInfo face) {

  cv::Mat aligned_face = _w600k->AlignFace(frame, face.landmarks,
                                           refer_points.align_reference_point);

  std::vector<Ort::Value> output_tensor = _w600k->RunInference(aligned_face);

  FaceVector Userfeature = _w600k->Postprocess(output_tensor);

  Userfeature.SetAttribute(id, name);

  return Userfeature;
}

bool ModelRunner::reco_result(cv::Mat &frame, cv::Mat current_frame) {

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

  cv::Mat aligned_face_1 = _w600k->AlignFace(frame, face.landmarks, src_points);
  cv::Mat aligned_face_2 =
      _w600k->AlignFace(current_frame, current_face.landmarks,
                        src_points); // 进行放射变换

  std::vector<Ort::Value> output_regist_tensor =
      _w600k->RunInference(aligned_face_1);

  std::vector<Ort::Value> output_current_tensor =
      _w600k->RunInference(aligned_face_2);

  FaceVector target_vector;
  FaceVector current_vector;
  target_vector = _w600k->Postprocess(output_regist_tensor);
  current_vector = _w600k->Postprocess(output_current_tensor);

  float score = _w600k->CalculateSimilarity(target_vector.feature_vector,
                                            current_vector.feature_vector);

  spdlog::info("Similarity Score: {}", score);

  return _w600k->CheckEqual(score, _w600k->target_score);
};

void ModelRunner::StartInference(ThreadCapture *cap) {
  if (!cap->_running) {
    return; // 已经停止，直接放行，不再跑推理
  }
  cv::Mat frame;

  // 只取一次
  if (!cap->_frame_queue.try_pop(frame) || frame.empty()) {
    // 队列空或者帧无效，稍微睡一下避免死循环打爆 CPU
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return;
  }

  // spdlog::info("The frame size {} x {}", frame.cols, frame.rows);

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

    cap->_display_queue.push(frame.clone());
  } else {
    spdlog::warn("Fake Face on Cam {}", cap->_camera.id);
  }
}

void ModelRunner::FrameInference(ThreadCapture *cap) {
  if (!cap->_running) {
    return; // 已经停止，直接放行，不再跑推理
  }
  cv::Mat frame;

  // 只取一次
  if (!cap->_frame_queue.try_pop(frame) || frame.empty()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return;
  }

  // spdlog::info("The frame size {} x {}", frame.cols, frame.rows);

  std::vector<SCRFD::FaceInfo> faces = SCRFD_get_face(frame);

  bool is_real_person = liveness_detect(frame, 0.7);
  std::string liveness_result;
  if (is_real_person) {
    liveness_result = "YES";
  } else {
    liveness_result = "NO";
  }

  if (is_real_person) {
    for (const auto &face : faces) {

      cv::Rect safe_rect = cv::Rect(0, 0, frame.cols, frame.rows);

      // 2. 可选：如果裁剪后太小，跳过
      if (safe_rect.width < 10 || safe_rect.height < 10) {
        spdlog::warn("Face rect too small after clipping, skip");
        continue;
      }

      // 3. 安全裁剪
      Info_from_SCRFD info;
      info.faceinfo = face;

      cv::Mat roi = frame(safe_rect).clone();
      info.frame = std::move(roi);

      cv::rectangle(frame, face.rect, cv::Scalar(0, 255, 0), 2);

      // 2. 画置信度 (红色文字)
      std::string score_text = cv::format("%.2f", face.score);

      cv::putText(frame, score_text, cv::Point(face.rect.x, face.rect.y - 5),
                  cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 2);

      cv::putText(frame, liveness_result,
                  cv::Point(face.rect.x + 50, face.rect.y - 5),
                  cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 2);

      if (!cap->_faceinfo_queue.try_push(info)) {
        spdlog::warn(
            "ModelRunner::FrameInference:Faceinfo queue full, drop frame");
      }
    }

    if (!cap->_display_queue.try_push(frame.clone())) {
      spdlog::warn(
          "ModelRunner::FrameInference:Display queue full, drop frame");
    }
  } else {
    spdlog::warn("ModelRunner::FrameInference: Fake Face on Cam {}",
                 cap->_camera.id);
  }
}

void ModelRunner::FeatureInference(ThreadCapture *cap) {
  if (!cap->_running) {
    return; // 已经停止，直接放行，不再跑推理
  }
  Info_from_SCRFD info;
  if (cap->_faceinfo_queue.try_pop(info)) {
    // ✅ 安全：task.face_roi 和 task.info 绝对匹配
    auto feature = w600k_get_feature(info.frame, info.faceinfo);

    // 发送最终结果
    if (cap->_feature_queue.try_push(std::move(feature))) {
      spdlog::warn("ModelRunner:Feature queue full, drop frame");
    }

    // spdlog::info("ModelRunner: Success get feature from Camera
    // {}!",cap->_camera.name);
    //  task 析构时自动释放 face_roi 内存
  } else {
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
}

void ModelRunner::StartInference_Video(VideoThreadCapture *cap) {
  if (!cap->_running) {
    return; // 已经停止，直接放行，不再跑推理
  }
  cv::Mat frame;

  // 只取一次
  if (!cap->_frame_queue.try_pop(frame) || frame.empty()) {
    // 队列空或者帧无效，稍微睡一下避免死循环打爆 CPU
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return;
  }

  // spdlog::info("The frame size {} x {}", frame.cols, frame.rows);

  std::vector<SCRFD::FaceInfo> faces = SCRFD_get_face(frame);

  bool is_real_person = liveness_detect(frame, 0.5);

  for (const auto &face : faces) {
    // 1. 画框 (绿色)
    cv::rectangle(frame, face.rect, cv::Scalar(0, 255, 0), 2);

    // 2. 画置信度 (红色文字)
    std::string score_text = cv::format("%.2f", face.score);
    cv::putText(frame, score_text, cv::Point(face.rect.x, face.rect.y - 5),
                cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 2);
  }

  cap->_display_queue.push(frame.clone());
}

void ModelRunner::FeatureInference_Video(VideoThreadCapture *cap) {
  if (!cap->_running) {
    return; // 已经停止，直接放行，不再跑推理
  }
  Info_from_SCRFD info;
  if (cap->_faceinfo_queue.try_pop(info)) {
    // ✅ 安全：task.face_roi 和 task.info 绝对匹配
    auto feature = w600k_get_feature(info.frame, info.faceinfo);

    // 发送最终结果
    if (cap->_feature_queue.try_push(std::move(feature))) {
      spdlog::warn(
          "ModelRunner::FeatureInference_Video:Feature queue full, drop frame");
    }

    // spdlog::info("ModelRunner: Success get feature from Camera
    // {}!",cap->_camera.name);
    //  task 析构时自动释放 face_roi 内存
  } else {
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
}

void ModelRunner::FrameInference_Video(VideoThreadCapture *cap) {
  if (!cap->_running) {
    return; // 已经停止，直接放行，不再跑推理
  }
  cv::Mat frame;

  // 只取一次
  if (!cap->_frame_queue.try_pop(frame) || frame.empty()) {
    // 队列空或者帧无效，稍微睡一下避免死循环打爆 CPU
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return;
  }

  // spdlog::info("The frame size {} x {}", frame.cols, frame.rows);

  std::vector<SCRFD::FaceInfo> faces = SCRFD_get_face(frame);

  bool is_real_person = liveness_detect(frame, 0.7);
  std::string liveness_result;
  if (is_real_person) {
    liveness_result = "YES";
  } else {
    liveness_result = "NO";
  }
  for (const auto &face : faces) {

    cv::Rect safe_rect = cv::Rect(0, 0, frame.cols, frame.rows);

    // 2. 可选：如果裁剪后太小，跳过
    if (safe_rect.width < 10 || safe_rect.height < 10) {
      spdlog::warn("Face rect too small after clipping, skip");
      continue;
    }

    // 3. 安全裁剪
    Info_from_SCRFD info;
    info.faceinfo = face;

    cv::Mat roi = frame(safe_rect).clone();
    info.frame = std::move(roi);

    cv::rectangle(frame, face.rect, cv::Scalar(0, 255, 0), 2);

    // 2. 画置信度 (红色文字)
    std::string score_text = cv::format("%.2f", face.score);

    cv::putText(frame, score_text, cv::Point(face.rect.x, face.rect.y - 5),
                cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 2);

    cv::putText(frame, liveness_result,
                cv::Point(face.rect.x + 50, face.rect.y - 5),
                cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 2);

    if (!cap->_faceinfo_queue.try_push(info)) {
      spdlog::warn("ModelRunner:Faceinfo queue full, drop frame");
    }
  }

  if (!cap->_display_queue.try_push(frame.clone())) {
    spdlog::warn(
        "ModelRunner::FrameInference_Video:Display queue full, drop frame");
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