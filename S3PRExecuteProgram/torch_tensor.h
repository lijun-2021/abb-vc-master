//#pragma once
//
//#define COMPILER_MSVC
//#define NOMINMAX
//
//
//#include <torch/torch.h>
//#include <torch/script.h>
//#include <vector>
//#include <string>
//#include <stdexcept>
//
//
//class TorchInference {
//public:
//    // 构造函数：加载模型文件
//    //explicit TorchInference(const std::string& model_path);
//	explicit TorchInference(const char* modelPath);
//
//    // 析构函数（默认）
//    ~TorchInference() = default;
//
//    // 单样本预测（输入为 vector<float>）
//    float predict(const std::vector<float>& input_data);
//
//    // 批量预测（输入为 vector<vector<float>>）
//    std::vector<float> predict_batch(const std::vector<std::vector<float>>& batch_data);
//
//    // 原始张量接口（高级用户）
//    torch::Tensor predict_tensor(const torch::Tensor& input_tensor);
//
//private:
//    torch::jit::script::Module model_;  // LibTorch 模型
//
//    // 输入维度校验
//    void validate_input_shape(const torch::Tensor& tensor);
//};