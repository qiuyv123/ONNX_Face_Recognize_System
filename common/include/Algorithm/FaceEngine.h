#pragma once
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "spdlog/spdlog.h"

#include <onnxruntime_cxx_api.h>
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>

class onnx_engine_base {
public:
  onnx_engine_base(const std::string &model_name)
      : _model_name(model_name) {

        };

  void show_name();

  std::string print_shape(const std::vector<std::int64_t> &Dimension_vector);

  int calculate_product(const std::vector<std::int64_t> &Dimension_vector);

  Ort::Value mat_to_tensor(cv::Mat &frame,
                           const std::vector<std::int64_t> &shape);

  void get_input_Introspection();

  void get_output_Introspection();

  std::vector<Ort::Value> RunInference(const cv::Mat &frame);

protected:
  void init_model(
      const std::string &model_path, int num_threads = 2,
      std::function<void(Ort::SessionOptions &)> custom_config = nullptr) {
    session_options.SetInterOpNumThreads(2);

    if (custom_config) {
      custom_config(session_options);
    }

    get_input_Introspection();
    get_output_Introspection();

    spdlog::info("The {} model is init successful!", _model_name);
  }

  // 加载会话对象
  void load_session(std::string &model_name, std::string &model_path) {
    std::filesystem::path path(model_path);

    std::basic_string<ORTCHAR_T> model_file = path.native();

    try {
      session = std::make_unique<Ort::Session>(GetEnv(), model_file.c_str(),
                                               session_options);
    } catch (const Ort::Exception &e) {
      spdlog::error("ONNX Load Error:{}", e.what());
    }
  }

  // 预处理
  virtual Ort::Value Preprocess(const cv::Mat &frame) {
    int64_t target_h = input_shapes[2];
    int64_t target_w = input_shapes[3];

    cv::Mat cvt_frame;

    preprocessed_blob = cvt_frame;
    // 参数说明：
    // frame: 输入原图
    // 1.0/255.0: 归一化缩放系数 (像素值 * 系数)
    // Size(target_w, target_h): 缩放大小
    // Scalar(0,0,0): 均值 (若模型需要减均值可在此设置)
    // true: 是否交换 R 和 B 通道 (OpenCV 是 BGR，模型通常要 RGB)
    // false: 是否进行剪裁
    cv::dnn::blobFromImage(frame, cvt_frame, 1.0 / 255.0,
                           cv::Size(target_h, target_w), cv::Scalar(0, 0, 0),
                           true, false);

    return mat_to_tensor(cvt_frame, input_shapes);
  };

  virtual void Postprocess(std::vector<Ort::Value> &output_tensors) = 0;

  // 让子类能访问 session，如果需要的话
  Ort::AllocatorWithDefaultOptions allocator;
  std::vector<std::string> input_names; // 存放所有输入节点的名称
  std::vector<std::int64_t> input_shapes;
  std::vector<std::string> output_names;

  cv::Mat preprocessed_blob;

  Ort::Value input_tensor;
  std::unique_ptr<Ort::Session> session;
  Ort::SessionOptions session_options;

private:
  std::string _model_name;

  static Ort::Env &GetEnv() {
    static Ort::Env env(ORT_LOGGING_LEVEL_WARNING, "Global_Engine");
    return env;
  }
};
