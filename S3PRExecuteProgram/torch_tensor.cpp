//#include "torch_tensor.h"
//#include <iostream>
//
////TorchInference::TorchInference(const std::string& model_path) {
////    try {
////        // 加载模型
////        model_ = torch::jit::load(model_path);
////        model_.eval();  // 切换为推理模式
////        std::cout << "成功加载模型: " << model_path << std::endl;
////    }
////    catch (const c10::Error& e) {
////        throw std::runtime_error("模型加载失败: " + std::string(e.what()));
////    }
////}
//
//TorchInference::TorchInference(const char* modelPath) {
//	
//	if (!torch::cuda::is_available()) {
//		std::cerr << "CUDA not available!" << std::endl;
//		//return -1;
//	}
//	//torch::Device device(torch::kCUDA);
//	try {
//		// 加载模型
//		model_ = torch::jit::load(modelPath);
//		model_.eval();  // 切换为推理模式
//		//model_.to(device);  // 将模型移动到GPU
//		std::cout << "成功加载模型: " << modelPath << std::endl;
//	}
//	catch (const c10::Error& e) {
//		throw std::runtime_error("模型加载失败: " + std::string(e.what()));
//	}
//}
//
//float TorchInference::predict(const std::vector<float>& input_data) {
//    // 转换为张量
//    torch::Tensor input_tensor = torch::from_blob(
//        const_cast<float*>(input_data.data()),
//        { 1, static_cast<int64_t>(input_data.size()) },  // 形状 [1, features]
//        torch::kFloat32
//    );
//    validate_input_shape(input_tensor);
//
//    // 执行推理
//    torch::Tensor output = predict_tensor(input_tensor);
//    return output.item<float>();
//}
//
//std::vector<float> TorchInference::predict_batch(
//    const std::vector<std::vector<float>>& batch_data)
//{
//    // 转换为二维张量
//    std::vector<float> flattened;
//    for (const auto& vec : batch_data) {
//        flattened.insert(flattened.end(), vec.begin(), vec.end());
//    }
//
//    torch::Tensor input_tensor = torch::from_blob(
//        flattened.data(),
//        { static_cast<int64_t>(batch_data.size()),
//         static_cast<int64_t>(batch_data[0].size()) },
//        torch::kFloat32
//    );
//    validate_input_shape(input_tensor);
//
//    // 批量推理
//    torch::Tensor output = predict_tensor(input_tensor);
//
//    // 转换为 vector<float>
//    auto output_accessor = output.accessor<float, 2>();
//    std::vector<float> results;
//    for (int i = 0; i < output.size(0); ++i) {
//        results.push_back(output_accessor[i][0]);
//    }
//    return results;
//}
//
//torch::Tensor TorchInference::predict_tensor(const torch::Tensor& input_tensor) {
//    try {
//        torch::NoGradGuard no_grad;  // 禁用梯度计算
//        return model_.forward({ input_tensor }).toTensor();
//    }
//    catch (const c10::Error& e) {
//        throw std::runtime_error("Inference failed: " + std::string(e.what()));
//    }
//}
//
//void TorchInference::validate_input_shape(const torch::Tensor& tensor) {
//    if (tensor.sizes().size() != 2 || tensor.size(1) != 74) {
//        throw std::invalid_argument(
//            "Input tensor must be of shape [N, 100], got " +
//            std::to_string(tensor.sizes().size()) + "D tensor"
//        );
//    }
//}