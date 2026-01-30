#include "Inference.h"

MiniFASNetV2::Liveness_result
MiniFASNetV2::Postprocess(std::vector<Ort::Value> &output_tensors) {
  MiniFASNetV2::Liveness_result result;

  const float *output_ptr = output_tensors[0].GetTensorMutableData<float>();

  float v0 = output_ptr[0];
  float v1 = output_ptr[1];
  float v2 = output_ptr[2];

  float max_v = std::max({v0, v1, v2});
  float exp0 = std::exp(v0 - max_v);
  float exp1 = std::exp(v1 - max_v);
  float exp2 = std::exp(v2 - max_v);
  float sum = exp0 + exp1 + exp2;

  // 3. 得到最终的概率 (0.0 ~ 1.0)
  result.display_device_attack = exp0 / sum; // 真脸概率
  result.photo_attack = exp1 / sum;          // 照片攻击概率
  result.score = exp2 / sum;                 // 屏幕攻击概率
  return result;
}