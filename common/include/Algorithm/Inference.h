#include "FaceEngine.h"
#include "VideoStreamCreater.h"

#include <filesystem>
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/opencv.hpp>

struct rerference_points {
  float align_reference_point[5][2] = {
      {38.2946f, 51.6963f}, // 左眼
      {73.5318f, 51.5014f}, // 右眼
      {56.0252f, 71.7366f}, // 鼻尖
      {41.5493f, 92.3655f}, // 左嘴角
      {70.7299f, 92.2041f}  // 右嘴角
  };
};

extern rerference_points refer_points;

struct InferenceResult {
  int id;
  cv::Mat image;
  bool is_live;
};

struct FaceVector {
  FaceVector() {}

  FaceVector(int id, std::string name, std::vector<float> feature_vector)
      : _id(id), _name(name), feature_vector(feature_vector) {
    spdlog::info("new User id: {},name: {}", id, name);
  }

  void SetAttribute(int id, std::string name) {
    _id = id;
    _name = name;
  }
  std::vector<float> feature_vector;

private:
  int _id = 000;
  std::string _name = "null";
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

  bool CheckEqual(float score, float target_score);

  float target_score = 0.5;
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

  static bool liveness_detect(cv::Mat &frame, float Expectedscore = 0.6);

  static FaceVector ExtractUserFeature(cv::Mat frame, int id, std::string name,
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

  static bool reco_result(cv::Mat &frame, cv::Mat current_frame);

  static void StartInference(cv::Mat frame,
                             std::unique_ptr<ThreadCapture> videothread);

  static void
  draw_on(cv::Mat &image, const std::vector<SCRFD::FaceInfo> &faces,
          const std::vector<std::vector<cv::Point2f>> &landmarks_list);
};
