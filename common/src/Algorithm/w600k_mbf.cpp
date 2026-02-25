#include "Inference.h"
FaceVector
ExtractFeature::Postprocess(std::vector<Ort::Value> &output_tensors) {
  const float *feature_ptr = output_tensors[0].GetTensorMutableData<float>();

  const int feature_dim = 512;
  facevector.feature_vector.assign(feature_ptr, feature_ptr + feature_dim);

  auto normalize = [&](std::vector<float> &feature) {
    float sum = 0;
    // 1. 计算平方和
    for (float val : feature) {
      sum += val * val;
    }
    // 2. 计算模长 (L2范数)
    float norm = std::sqrt(sum);

    // 3. 除以模长 (防止除以0)
    if (norm > 1e-6) {
      for (float &val : feature) {
        val /= norm;
      }
    }
  };

  normalize(facevector.feature_vector);

  return facevector;
}

std::vector<float>
ExtractFeature::Feature_vector(std::vector<Ort::Value> &output_tensors) {
  const float *feature_ptr = output_tensors[0].GetTensorMutableData<float>();

  const int feature_dim = 512;
  feature_vector.assign(feature_ptr, feature_ptr + feature_dim);

  auto normalize = [&](std::vector<float> &feature) {
    float sum = 0;
    // 1. 计算平方和
    for (float val : feature) {
      sum += val * val;
    }
    // 2. 计算模长 (L2范数)
    float norm = std::sqrt(sum);

    // 3. 除以模长 (防止除以0)
    if (norm > 1e-6) {
      for (float &val : feature) {
        val /= norm;
      }
    }
  };

  normalize(feature_vector);

  return feature_vector;
}

cv::Mat ExtractFeature::AlignFace(const cv::Mat &src_img,
                                  const std::vector<cv::Point2f> &landmarks,
                                  float target_points[5][2]) {
  for (const auto &p : landmarks) {
    landmarks_point.push_back(p);
  }

  for (int i = 0; i < 5; i++) {
    standard_point.push_back(
        cv::Point2f(target_points[i][0], target_points[i][1]));
  }

  // 3. 计算仿射变换矩阵 M (2x3 矩阵)
  // estimateAffinePartial2D
  // 会计算如何旋转、缩放、平移，才能把你的脸对齐到标准点
  cv::Mat M = cv::estimateAffinePartial2D(landmarks_point, standard_point);

  // 4. 执行仿射变换
  cv::warpAffine(src_img, aligned_face, M, cv::Size(112, 112));

  return aligned_face;
}

bool ExtractFeature::CheckEqual(float score, float target_score) {
  if (score > target_score) {
    spdlog::info("The score is Satisfy the conditions ");
    spdlog::info("success!");
    return true;
  } else {
    spdlog::error("Not Satisfy the conditions");
    spdlog::error("Not equal person");
    return false;
  }
}

float ExtractFeature::CalculateSimilarity(const std::vector<float> &v1,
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

  float score = dot_product / (std::sqrt(norm_v1) * std::sqrt(norm_v2) + 1e-10);
  // 如果之前已经做过 L2 归一化，norm_v1 和 norm_v2 应该都约等于
  // 1 此时相似度直接等于 dot_product
  return score;
}