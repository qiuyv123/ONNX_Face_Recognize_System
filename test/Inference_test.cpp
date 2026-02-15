#include "Config_Loader.h"
#include "Inference.h"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/opencv.hpp"
#include "gtest/gtest.h"
#include <filesystem>

namespace fs = std::filesystem;

TEST(InferenceTest, SCRFDTest) {
  std::string test_picture_path = "D:/A_Qtprogram/Face_reco/test/picture/1.jpg";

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

TEST(InferenceTest, LivenessTest) {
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

/*TEST(InferenceTest, FeaturesTest) {
  std::string test_picture_path = "D:/A_Qtprogram/Face_reco/test/picture/2.jpg";
  cv::Mat frame = cv::imread(test_picture_path);
  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/buffalo_s/2d106det.onnx";
  ASSERT_TRUE(fs::exists(model_path)) << "模型文件不存在: " << model_path;

  FeatureDet detect_f("features_detect", model_path);

  SCRFD::FaceInfo face = ModelRunner::SCRFD_get_face(frame)[0];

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
}*/

TEST(InferenceTest, ExtractFeature) {
  std::string regist_path = "D:/A_Qtprogram/Face_reco/test/picture/1.jpg";
  std::string current_path = "D:/A_Qtprogram/Face_reco/test/picture/3.jpg";
  float src_points[5][2] = {
      {38.2946f, 51.6963f}, // 左眼
      {73.5318f, 51.5014f}, // 右眼
      {56.0252f, 71.7366f}, // 鼻尖
      {41.5493f, 92.3655f}, // 左嘴角
      {70.7299f, 92.2041f}  // 右嘴角
  };
  auto cal_sim = [&](const std::vector<float> &v1,
                     const std::vector<float> &v2) {
    if (v1.size() != v2.size())
      return 0.0f;

    float dot_product = 0.0f;
    float norm_v1 = 0.0f;
    float norm_v2 = 0.0f;

    for (size_t i = 0; i < v1.size(); ++i) {
      dot_product += v1[i] * v2[i];
      norm_v1 += v1[i] * v1[i];
      norm_v2 += v2[i] * v2[i];
    }

    float score =
        dot_product / (std::sqrt(norm_v1) * std::sqrt(norm_v2) + 1e-10);
    // 如果之前已经做过 L2 归一化，norm_v1 和 norm_v2 应该都约等于
    // 1 此时相似度直接等于 dot_product
    return score;
  };

  auto align_face = [&](const cv::Mat &src_img,
                        const std::vector<cv::Point2f> &landmarks) {
    std::vector<cv::Point2f> dst_pts;
    for (const auto &p : landmarks) {
      dst_pts.push_back(p);
    }

    // 2. 准备目标点 (标准参考点)
    std::vector<cv::Point2f> src_pts_ref;
    for (int i = 0; i < 5; i++) {
      src_pts_ref.push_back(cv::Point2f(src_points[i][0], src_points[i][1]));
    }

    // 3. 计算仿射变换矩阵 M (2x3 矩阵)
    // estimateAffinePartial2D
    // 会计算如何旋转、缩放、平移，才能把你的脸对齐到标准点
    cv::Mat M = cv::estimateAffinePartial2D(dst_pts, src_pts_ref);

    // 4. 执行仿射变换
    cv::Mat aligned_face;
    cv::warpAffine(src_img, aligned_face, M, cv::Size(112, 112));

    return aligned_face;
  };
  cv::Mat frame = cv::imread(regist_path);
  cv::Mat current_frame = cv::imread(current_path);

  if (frame.empty() || current_frame.empty()) {

    spdlog::error("Read picture FAILED!");
    FAIL();
  } else {
    spdlog::info("Read picture success!");
  }

  SCRFD::FaceInfo face = ModelRunner::SCRFD_get_face(frame)[0];
  SCRFD::FaceInfo current_face =
      ModelRunner::SCRFD_get_face(current_frame)[0]; // 获取人脸

  cv::Mat aligned_face_1 = align_face(frame, face.landmarks);
  cv::Mat aligned_face_2 =
      align_face(current_frame, current_face.landmarks); // 进行放射变换

  std::string model_path =
      "D:/A_Qtprogram/Face_reco/models/buffalo_s/w600k_mbf.onnx";
  ASSERT_TRUE(fs::exists(model_path)) << "模型文件不存在: " << model_path;

  ExtractFeature extc_f("feature", model_path);

  std::vector<Ort::Value> output_regist_tensor =
      extc_f.RunInference(aligned_face_1);

  std::vector<Ort::Value> output_current_tensor =
      extc_f.RunInference(aligned_face_2);

  ExtractFeature::FaceVector target_vector;
  ExtractFeature::FaceVector current_vector;
  target_vector = extc_f.Postprocess(output_regist_tensor);
  current_vector = extc_f.Postprocess(output_current_tensor);

  float score =

      cal_sim(target_vector.feature_vector, current_vector.feature_vector);

  spdlog::info("Similarity Score: {}", score);

  bool is_equal =
      (target_vector.feature_vector == current_vector.feature_vector);

  if (is_equal) {
    spdlog::info("success!");
  } else {
    spdlog::error("Not equal person");
  }
}

TEST(YAMLTest, ShowModel) {
  ConfigLoader util;
  std::map<std::string, std::map<int, ModelInfo>> model_list =
      util.yaml_model_praser("D:/A_Qtprogram/Face_reco/config/config.yaml");

  std::map<int, ModelInfo> defult = model_list["default"];

  for (auto &[id, info] : defult) {
    std::cout << "ID: " << id << " "; // 打印 Key
    info.show_modelinfo();            // 打印 Value
  }
}

TEST(SanityCheck, SingleThread_SCRFD_Test) {
  // ---------------------------------------------------------
  // 1. 硬件配置 (最容易出错的地方)
  // ---------------------------------------------------------
  int camera_index = 1;
  cv::VideoCapture cap(camera_index);

  // 设置一下分辨率，有时候默认分辨率太高会导致帧率低或者黑屏
  cap.set(cv::CAP_PROP_FRAME_WIDTH, 640);
  cap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);

  if (!cap.isOpened()) {
    spdlog::critical(
        "❌ Fatal: Cannot open camera index {}! Please check connection.",
        camera_index);
    return;
  }

  spdlog::info("✅ Camera opened successfully. Starting loop...");

  cv::Mat frame;
  int frame_count = 0;

  // ---------------------------------------------------------
  // 2. 主循环 (读取 -> 推理 -> 显示)
  // ---------------------------------------------------------
  while (true) {
    // A. 读取一帧
    cap >> frame;

    if (frame.empty()) {
      spdlog::warn("⚠️ Frame is empty. Skipping...");
      continue;
    }

    // B. SCRFD 推理 (核心逻辑)
    // 这一步是同步阻塞的，必须等结果出来才会往下走
    auto start = std::chrono::high_resolution_clock::now();

    std::vector<SCRFD::FaceInfo> faces = ModelRunner::SCRFD_get_face(frame);

    auto end = std::chrono::high_resolution_clock::now();
    double latency =
        std::chrono::duration<double, std::milli>(end - start).count();

    // C. 绘制结果
    for (const auto &face : faces) {
      // 1. 画框 (绿色)
      cv::rectangle(frame, face.rect, cv::Scalar(0, 255, 0), 2);

      // 2. 画置信度 (红色文字)
      std::string score_text = cv::format("%.2f", face.score);
      cv::putText(frame, score_text, cv::Point(face.rect.x, face.rect.y - 5),
                  cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 2);
    }

    // D. 显示性能信息
    std::string debug_info =
        cv::format("FPS: %.1f | Faces: %d | Latency: %.1f ms",
                   1000.0 / (latency + 1e-5), // 粗略估算FPS
                   (int)faces.size(), latency);
    cv::putText(frame, debug_info, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX,
                0.7, cv::Scalar(255, 255, 0), 2);

    // E. 显示窗口
    cv::imshow("Sanity Check - SCRFD", frame);

    // F. 按键退出 (等待 1ms)
    if (cv::waitKey(1) == 27) { // ESC 键
      spdlog::info("User requested exit.");
      break;
    }

    frame_count++;
    if (frame_count % 30 == 0) {
      spdlog::info("Running... Frame #{}", frame_count);
    }
  }

  cap.release();
  cv::destroyAllWindows();
}

TEST(SanityCheck, SingleThread_Feature_Test) {
  // ---------------------------------------------------------
  // 1. 硬件配置 (最容易出错的地方)
  // ---------------------------------------------------------
  int camera_index = 1;
  cv::VideoCapture cap(camera_index);

  // 设置一下分辨率，有时候默认分辨率太高会导致帧率低或者黑屏
  cap.set(cv::CAP_PROP_FRAME_WIDTH, 640);
  cap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);

  if (!cap.isOpened()) {
    spdlog::critical(
        "❌ Fatal: Cannot open camera index {}! Please check connection.",
        camera_index);
    return;
  }

  spdlog::info("✅ Camera opened successfully. Starting loop...");

  cv::Mat frame;
  int frame_count = 0;

  // ---------------------------------------------------------
  // 2. 主循环 (读取 -> 推理 -> 显示)
  // ---------------------------------------------------------
  while (true) {
    // A. 读取一帧
    cap >> frame;

    if (frame.empty()) {
      spdlog::warn("⚠️ Frame is empty. Skipping...");
      continue;
    }

    // B. SCRFD 推理 (核心逻辑)
    // 这一步是同步阻塞的，必须等结果出来才会往下走
    auto start = std::chrono::high_resolution_clock::now();

    std::vector<SCRFD::FaceInfo> faces = ModelRunner::SCRFD_get_face(frame);

    auto end = std::chrono::high_resolution_clock::now();
    double latency =
        std::chrono::duration<double, std::milli>(end - start).count();

    // C. 绘制结果
    for (const auto &face : faces) {
      // 1. 画框 (绿色)
      cv::rectangle(frame, face.rect, cv::Scalar(0, 255, 0), 2);

      // 2. 画置信度 (红色文字)
      std::string score_text = cv::format("%.2f", face.score);
      cv::putText(frame, score_text, cv::Point(face.rect.x, face.rect.y - 5),
                  cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 2);
    }

    // D. 显示性能信息
    std::string debug_info =
        cv::format("FPS: %.1f | Faces: %d | Latency: %.1f ms",
                   1000.0 / (latency + 1e-5), // 粗略估算FPS
                   (int)faces.size(), latency);
    cv::putText(frame, debug_info, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX,
                0.7, cv::Scalar(255, 255, 0), 2);

    // E. 显示窗口
    cv::imshow("Sanity Check - SCRFD", frame);

    // F. 按键退出 (等待 1ms)
    if (cv::waitKey(1) == 27) { // ESC 键
      spdlog::info("User requested exit.");
      break;
    }

    frame_count++;
    if (frame_count % 30 == 0) {
      spdlog::info("Running... Frame #{}", frame_count);
    }
  }

  cap.release();
  cv::destroyAllWindows();
}