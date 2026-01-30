#include "FaceEngine.h"

#include <filesystem>
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/opencv.hpp>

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

class RunModel {
public:
  static std::vector<SCRFD::FaceInfo> SCRFD_get_face(cv::Mat &frame) {
    std::string test_picture_path =
        "D:/A_Qtprogram/Face_reco/test/picture/IMG_202404018690_389x566.jpg";

    std::string model_path =
        "D:/A_Qtprogram/Face_reco/models/buffalo_s/det_500m.onnx";

    if (!(std::filesystem::exists(model_path))) {
      spdlog::error("模型文件不存在: {}", model_path);
    }
    if (!(std::filesystem::exists(test_picture_path))) {
      spdlog::error("图片文件不存在: {}", model_path);
    }

    SCRFD scrfd("scrfd", model_path);

    cv::Mat test_png = cv::imread(test_picture_path);

    std::vector<Ort::Value> output_tensors =
        scrfd.RunInference(test_png, 640, 640);

    std::vector<SCRFD::FaceInfo> persons =
        scrfd.PostProcess(output_tensors, 0.5f, 0.4f);

    std::vector<SCRFD::FaceInfo> selected_persons;

    scrfd.perform_nms(persons, selected_persons);
    return selected_persons;
  }
};