#include "FaceEngine.h"

#include <filesystem>
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/opencv.hpp>

struct InferenceResult {
  int id;
  cv::Mat image;
  bool is_live;
};

class MiniFASNetV2 : public onnx_engine_base {
public:
  struct Liveness_result {
    float score;
    float photo_attack;
    float display_device_attack;
  };

  MiniFASNetV2(std::string name, std::string path) : onnx_engine_base(name) {
    load_session(name, path);

    if (session == nullptr) {
      throw std::runtime_error(
          "Critical: Session pointer is null after load_session");
    }

    init_model(path);
  }

  Liveness_result Postprocess(std::vector<Ort::Value> &output_tensors);
};

class SCRFD : public onnx_engine_base {
public:
  struct FaceInfo {
    cv::Rect2f rect;
    float score;
    std::vector<cv::Point2f> landmarks;
  };

  SCRFD(std::string name, std::string path) : onnx_engine_base(name) {
    onnx_engine_base::load_session(name, path);

    if (session == nullptr) {
      throw std::runtime_error(
          "Critical: Session pointer is null after load_session");
    }

    onnx_engine_base::init_model(path);
  }

  std::vector<FaceInfo> PostProcess(std::vector<Ort::Value> &output_tensors,
                                    float conf_threshold = 0.0f,
                                    float nms_threshold = 0.45f);

  void perform_nms(std::vector<SCRFD::FaceInfo> &input,
                   std::vector<SCRFD::FaceInfo> &output);

private:
  std::vector<FaceInfo> results;

  void decode_stride_data(std::vector<SCRFD::FaceInfo> &candidates,
                          const float *score_ptr, const float *bbox_ptr,
                          const float *kps_ptr, int stride, int num_anchors);

  std::vector<Ort::Value> output_tensor;

  std::vector<SCRFD::FaceInfo> _candidates;
  float _nms_threshold;
  float _conf_threshold;
  std::vector<int> _strides;
};

class FeatureDet : public onnx_engine_base {
public:
  FeatureDet(std::string name, std::string path) : onnx_engine_base(name) {
    onnx_engine_base::load_session(name, path);

    if (session == nullptr) {
      throw std::runtime_error(
          "Critical: Session pointer is null after load_session");
    }
    onnx_engine_base::init_model(path);
  }
  Ort::Value Preprocess(const cv::Mat &frame, SCRFD::FaceInfo &faceinfo);
  std::vector<std::vector<cv::Point2f>>
  Postprocess(std::vector<Ort::Value> &output_tensors);

  std::vector<Ort::Value> RunInference(const cv::Mat &frame,
                                       SCRFD::FaceInfo faceinfo);

private:
  cv::Mat trans_mat, invt_mat, _cvt_frame;
  std::vector<cv::Point2f> Features;
  std::vector<std::vector<cv::Point2f>> All_Features;
};

class ExtractFeature : public onnx_engine_base {
public:
  struct FaceVector {
    int id = 000;
    std::string name = "null";
    std::vector<float> feature_vector;
  };
  ExtractFeature(std::string name, std::string path) : onnx_engine_base(name) {
    onnx_engine_base::load_session(name, path);

    if (session == nullptr) {
      throw std::runtime_error(
          "Critical: Session pointer is null after load_session");
    }

    init_model(path);
  }

  FaceVector Postprocess(std::vector<Ort::Value> &output_tensors);
  cv::Mat AlignFace(const cv::Mat &src_img,
                    const std::vector<cv::Point2f> &landmarks,
                    float target_points[5][2]);

  float CalculateSimilarity(const std::vector<float> &v1,
                            const std::vector<float> &v2);

  cv::Mat aligned_face;
  std::vector<cv::Point2f> landmarks_point;
  std::vector<cv::Point2f> standard_point;
  FaceVector facevector;
};

class ModelRunner {
public:
  static std::vector<SCRFD::FaceInfo> SCRFD_get_face(cv::Mat &frame);
  static std::vector<std::vector<cv::Point2f>>
  get_face_featurepoint(cv::Mat &frame, SCRFD::FaceInfo &face);

  static bool liveness_detect(cv::Mat &frame, float score = 0.6);

  static bool reco_result(cv::Mat &frame, cv::Mat current_frame) {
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

    if (frame.empty() || current_frame.empty()) {

      spdlog::error("Read TARGET picture FAILED!");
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
      return true;
    } else {
      spdlog::error("Not equal person");
      return false;
    }
  };
  static void
  draw_on(cv::Mat &image, const std::vector<SCRFD::FaceInfo> &faces,
          const std::vector<std::vector<cv::Point2f>> &landmarks_list);
};
