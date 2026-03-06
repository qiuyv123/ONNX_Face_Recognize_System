#include "FaceEngine.h"
#include <iostream>

void onnx_engine_base::show_name() {
  std::cout << "model name is " << this->_model_name << std::endl;
}

std::string onnx_engine_base::print_shape(
    const std::vector<std::int64_t> &Dimension_vector) {
  std::stringstream dim_msg("");

  for (std::size_t i = 0; i < Dimension_vector.size(); i++) {
    dim_msg << Dimension_vector[i] << " x ";
  }
  dim_msg << Dimension_vector[Dimension_vector.size() - 1];
  return dim_msg.str();
}

int onnx_engine_base::calculate_product(
    const std::vector<std::int64_t> &Dimension_vector) {
  int total = 1;
  for (auto i : Dimension_vector) {
    total *= static_cast<int>(i);
  }

  return total;
}

Ort::Value
onnx_engine_base::mat_to_tensor(cv::Mat &frame,
                                const std::vector<std::int64_t> &shape) {
  auto input_shape = input_shapes;
  if (input_shape[0] == -1) {
    input_shape[0] = 1;
  }

  auto total_number_elements = calculate_product(input_shape);

  std::vector<float> input_tensor_values(
      total_number_elements); // 这里计算元素总量,检查帧的total*channel与元素总量是否相等

  if (!frame.isContinuous()) {
    frame = frame.clone();
  }

  auto memory_info =
      Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeDefault);

  return Ort::Value::CreateTensor<float>(
      memory_info, frame.ptr<float>(), total_number_elements,
      input_shape.data(), input_shape.size());
}

void onnx_engine_base::get_input_Introspection() {
  // 查询节点个数
  std::cout << "Input Node Name/Shape (" << session->GetInputCount()
            << "):" << std::endl;

  // 获取第i个节点的字符串名称
  for (std::size_t i = 0; i < session->GetInputCount(); i++) {
    input_names.emplace_back(
        session->GetInputNameAllocated(i, allocator).get());

    // 获取第i个输入的元数据后,获取张量的形状和类型详情
    input_shapes =
        session->GetInputTypeInfo(i).GetTensorTypeAndShapeInfo().GetShape();

    std::cout << "\t" << input_names.at(i) << " : " << print_shape(input_shapes)
              << std::endl;
  }
}

void onnx_engine_base::get_output_Introspection() {
  std::cout << "Output Node Name/Shape (" << session->GetOutputCount()
            << "):" << std::endl;

  // 遍历所有输出节点
  for (std::size_t i = 0; i < session->GetOutputCount(); i++) {
    // 获取输出名称
    output_names.emplace_back(
        session->GetOutputNameAllocated(i, allocator).get());

    // 获取输出形状
    auto output_shapes =
        session->GetOutputTypeInfo(i).GetTensorTypeAndShapeInfo().GetShape();
    std::cout << "\t" << output_names.at(i) << " : "
              << print_shape(output_shapes) << std::endl;
  }
}

std::vector<Ort::Value> onnx_engine_base::RunInference(const cv::Mat &frame,
                                                       int64_t height,
                                                       int64_t width) {
  Ort::Value input_tensor = Preprocess(frame, height, width);
  std::vector<const char *> input_names_char(input_names.size(), nullptr);

  std::transform(std::begin(input_names), std::end(input_names),
                 std::begin(input_names_char),
                 [&](const std::string &str) { return str.c_str(); });

  std::vector<const char *> output_names_char(output_names.size(), nullptr);
  std::transform(std::begin(output_names), std::end(output_names),
                 std::begin(output_names_char),
                 [&](const std::string &str) { return str.c_str(); });

  std::vector<Ort::Value> output_tensors;

  if (output_names_char.empty()) {
    spdlog::error("错误：没有定义输出节点名称！请检查 init_model 是否成功。");
    return {};
  }

  try {

    output_tensors =
        session->Run(Ort::RunOptions{nullptr}, input_names_char.data(),
                     &input_tensor, input_names_char.size(),
                     output_names_char.data(), output_names_char.size());

    assert(output_tensors.size() == output_names.size() &&
           output_tensors[0].IsTensor());
    // spdlog::info("FaceEngine: RunInference Done !");

  } catch (const Ort::Exception &exception) {
    spdlog::error("ERROR running model inference: {}", exception.what());
    exit(-1);
  }
  return output_tensors;
}
