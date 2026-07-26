/**
 * @file face_processor.cpp
 * @brief 人脸处理类实现文件
 * 
 * 实现基于深度学习的人脸检测、特征提取和识别功能
 */

#include "face_processor.h"
#include <algorithm>
#include <cctype>
#include <opencv2/imgcodecs.hpp>  // 图像读写
#include <opencv2/imgproc.hpp>    // 图像处理
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>

namespace {

cv::Mat readImageFile(const fs::path& path, int flags)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return {};
    }

    const std::istreambuf_iterator<char> begin(input);
    const std::istreambuf_iterator<char> end;
    const std::vector<unsigned char> encoded(begin, end);
    return encoded.empty() ? cv::Mat{} : cv::imdecode(encoded, flags);
}

bool writeImageFile(const fs::path& path, const cv::Mat& image)
{
    std::vector<unsigned char> encoded;
    if (!cv::imencode(path.extension().string(), image, encoded)) {
        return false;
    }

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        return false;
    }
    output.write(
        reinterpret_cast<const char*>(encoded.data()),
        static_cast<std::streamsize>(encoded.size()));
    return output.good();
}

} // namespace

bool FaceProcessor::isValidPersonName(const std::string& name)
{
    if (name.empty() || name == "." || name == ".."
        || name.back() == '.' || name.back() == ' ') {
        return false;
    }

    static constexpr char invalidCharacters[] = "<>:\"/\\|?*";
    if (name.find_first_of(invalidCharacters) != std::string::npos
        || std::any_of(name.begin(), name.end(), [](unsigned char ch) {
            return ch < 0x20 || ch == 0x7f;
        })) {
        return false;
    }

    std::string stem = name.substr(0, name.find('.'));
    std::transform(stem.begin(), stem.end(), stem.begin(), [](unsigned char ch) {
        return static_cast<char>(std::toupper(ch));
    });
    static const std::vector<std::string> reservedNames = {
        "CON", "PRN", "AUX", "NUL",
        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9",
    };
    return std::find(reservedNames.begin(), reservedNames.end(), stem) == reservedNames.end();
}

/**
 * @brief 构造函数 - 初始化模型和数据路径
 * 
 * 工作流程：
 * 1. 设置数据集目录和文件路径
 * 2. 搜索模型文件位置（处理不同运行环境）
 * 3. 加载 Caffe ResNet-10 人脸检测模型
 * 4. 加载 OpenFace 特征提取模型
 * 5. 确保数据集目录存在
 */
FaceProcessor::FaceProcessor()
    : datasetDir("faces_dataset"),                      // 数据集根目录
      modelFile(datasetDir / "embeddings.yml"),         // 训练模型保存文件
      labelsFile(datasetDir / "labels.txt")             // 人名标签文件
{
    // macOS .app 打包后，工作目录在 .app/Contents/MacOS
    // 需要搜索多个相对路径来定位模型文件
    // Windows/Linux 直接运行时通常在项目根目录
    std::vector<std::string> possiblePaths = {
        "./models/",                    // 当前目录下
        "../models/",                   // 上一级
        "../../models/",                // 上两级
        "../../../models/",             // 上三级
        "../../../../models/",          // 上四级
        "../../../../../models/",       // 上五级（macOS .app）
        "../../../../../../models/"     // 上六级（备用）
    };
    
    // 三个模型文件的路径
    std::string prototxtPath, caffeModelPath, embeddingModelPath;
    bool foundModels = false;
    
    std::cout << "[INFO] 当前工作目录: " << fs::current_path() << std::endl;
    
    // 遍历可能的路径，查找模型文件
    for (const auto& basePath : possiblePaths) {
        // ResNet-10 SSD 网络结构定义文件
        std::string testProto = basePath + "deploy.prototxt";
        // ResNet-10 SSD 预训练权重（FP16半精度浮点）
        std::string testCaffe = basePath + "res10_300x300_ssd_iter_140000_fp16.caffemodel";
        // OpenFace nn4.small2.v1 特征提取模型（Torch格式）
        std::string testEmbed = basePath + "openface_nn4.small2.v1.t7";
        
        // 检查三个文件是否都存在
        if (fs::exists(testProto) && fs::exists(testCaffe) && fs::exists(testEmbed)) {
            prototxtPath = testProto;
            caffeModelPath = testCaffe;
            embeddingModelPath = testEmbed;
            foundModels = true;
            std::cout << "[INFO] 找到模型文件！路径: " << basePath << std::endl;
            std::cout << "[INFO] Prototxt: " << fs::absolute(testProto) << std::endl;
            std::cout << "[INFO] Caffe Model: " << fs::absolute(testCaffe) << std::endl;
            std::cout << "[INFO] Embedding Model: " << fs::absolute(testEmbed) << std::endl;
            break;
        }
    }
    
    // 如果未找到模型文件，输出错误信息
    if (!foundModels) {
        std::cerr << "[ERROR] 未找到模型文件！" << std::endl;
        std::cerr << "[INFO] 尝试过的路径:" << std::endl;
        for (const auto& p : possiblePaths) {
            std::cerr << "  - " << fs::absolute(p + "deploy.prototxt") << std::endl;
        }
    }
    
    // 加载深度学习模型
    if (foundModels) {
        try {
            // 加载 Caffe 格式的 ResNet-10 SSD 人脸检测器
            // 这是一个端到端的深度神经网络，输入图像直接输出人脸位置
            faceDetector = cv::dnn::readNetFromCaffe(prototxtPath, caffeModelPath);
            std::cout << "[INFO] ✓ DNN 人脸检测器加载成功" << std::endl;
        } catch (const std::exception &e) {
            std::cerr << "[ERROR] 加载人脸检测器失败: " << e.what() << std::endl;
        }
        
        try {
            // 加载 Torch 格式的 OpenFace 特征提取模型
            // 该模型将96×96的人脸图像映射为128维特征向量
            faceEmbedder = cv::dnn::readNetFromTorch(embeddingModelPath);
            std::cout << "[INFO] ✓ OpenFace 特征提取模型加载成功" << std::endl;
        } catch (const std::exception &e) {
            std::cerr << "[ERROR] 加载特征提取模型失败: " << e.what() << std::endl;
        }
    }
    
    // 确保数据集目录存在
    ensureDatasetDir();
    
    // 自动加载之前训练的模型（如果存在）
    if (fs::exists(modelFile) && fs::exists(labelsFile)) {
        std::cout << "[INFO] 检测到已保存的训练模型，正在加载..." << std::endl;
        if (loadTrainedModel()) {
            std::cout << "[INFO] ✓ 已加载之前的训练模型，共 " << trainedEmbeddings.size() 
                      << " 个样本，" << labels.size() << " 个类别" << std::endl;
        } else {
            std::cout << "[WARN] 加载训练模型失败，需要重新训练" << std::endl;
        }
    } else {
        std::cout << "[INFO] 未检测到已训练的模型" << std::endl;
    }
}

/**
 * @brief 确保数据集目录存在，不存在则创建
 */
void FaceProcessor::ensureDatasetDir()
{
    if (!fs::exists(datasetDir)) {
        fs::create_directory(datasetDir);
    }
}

/**
 * @brief 使用 ResNet-10 SSD 深度神经网络检测图像中的人脸
 * 
 * @param img 输入图像（BGR格式，任意尺寸）
 * @return 检测到的人脸矩形框列表
 * 
 * 算法流程：
 * 1. 将图像转换为DNN输入格式（blob）
 * 2. 送入ResNet-10 SSD网络进行前向传播
 * 3. 解析网络输出，提取置信度>0.5的检测框
 * 4. 将归一化坐标转换为实际像素坐标
 */
std::vector<cv::Rect> FaceProcessor::detectFaces(const cv::Mat &img)
{
    std::vector<cv::Rect> faces;
    
    // 检查模型和图像是否有效
    if (faceDetector.empty() || img.empty()) return faces;
    
    // 准备DNN输入blob
    // 参数说明：
    // - img: 输入图像
    // - scalefactor=1.0: 不缩放像素值
    // - size=(300, 300): ResNet-10 SSD要求的输入尺寸
    // - mean=(104, 177, 123): ImageNet均值，用于归一化
    // - swapRB=false: 不交换R和B通道（OpenCV是BGR，Caffe也是BGR）
    // - crop=false: 不裁剪，直接resize
    cv::Mat blob = cv::dnn::blobFromImage(img, 1.0, cv::Size(300, 300), 
                                          cv::Scalar(104.0, 177.0, 123.0), false, false);
    
    // 设置网络输入并进行前向传播
    faceDetector.setInput(blob);
    cv::Mat detections = faceDetector.forward();
    
    // 处理检测结果
    // detections 形状: [1, 1, N, 7]
    // 其中 N 是检测到的目标数量
    // 每个检测有7个值: [batchId, classId, confidence, left, top, right, bottom]
    cv::Mat detectionMat(detections.size[2], detections.size[3], CV_32F, detections.ptr<float>());
    
    // 遍历所有检测结果
    for (int i = 0; i < detectionMat.rows; i++) {
        // 获取置信度（第3列，索引2）
        float confidence = detectionMat.at<float>(i, 2);
        
        // 只保留置信度大于0.5的检测结果
        if (confidence > 0.5) {
            // 提取边界框坐标（归一化坐标，范围0-1）
            // 索引3-6分别对应 left, top, right, bottom
            // 需要乘以图像尺寸转换为实际像素坐标
            int x1 = static_cast<int>(detectionMat.at<float>(i, 3) * img.cols);
            int y1 = static_cast<int>(detectionMat.at<float>(i, 4) * img.rows);
            int x2 = static_cast<int>(detectionMat.at<float>(i, 5) * img.cols);
            int y2 = static_cast<int>(detectionMat.at<float>(i, 6) * img.rows);
            
            // 确保矩形坐标在图像范围内（边界检查）
            x1 = std::max(0, x1);
            y1 = std::max(0, y1);
            x2 = std::min(img.cols - 1, x2);
            y2 = std::min(img.rows - 1, y2);
            
            if (x2 > x1 && y2 > y1) {
                faces.push_back(cv::Rect(x1, y1, x2 - x1, y2 - y1));
            }
        }
    }
    return faces;
}

bool FaceProcessor::saveFaceToDataset(const cv::Mat &face, const std::string &name)
{
    if (face.empty() || !isValidPersonName(name)) {
        return false;
    }

    try {
        ensureDatasetDir();
        fs::path personDir = datasetDir / fs::u8path(name);
        if (!fs::exists(personDir)) fs::create_directories(personDir);

        int idx = 1;
        fs::path file;
        do {
            file = personDir / (std::to_string(idx++) + ".png");
        } while (fs::exists(file));

        // 保存为OpenFace期望的尺寸 (96x96)
        cv::Mat resized;
        cv::resize(face, resized, cv::Size(96, 96));
        return writeImageFile(file, resized);
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to save dataset image: " << e.what() << std::endl;
        return false;
    }
}

bool FaceProcessor::loadLabels()
{
    labels.clear();
    if (!fs::exists(labelsFile)) return false;
    std::ifstream in(labelsFile);
    if (!in.is_open()) return false;
    int id; std::string name;
    while (in >> id >> std::quoted(name)) {
        if (id < 0 || !isValidPersonName(name) || labels.count(id) != 0) {
            labels.clear();
            return false;
        }
        labels[id] = name;
    }
    return in.eof() && !labels.empty();
}

bool FaceProcessor::saveLabels()
{
    std::ofstream out(labelsFile);
    if (!out.is_open()) return false;
    for (auto &kv: labels) {
        out << kv.first << " " << std::quoted(kv.second) << "\n";
    }
    return true;
}

cv::Mat FaceProcessor::extractEmbedding(const cv::Mat &face)
{
    if (faceEmbedder.empty() || face.empty()) return cv::Mat();
    
    cv::Mat processed = face.clone();
    
    // 将灰度图转换为RGB（OpenFace需要3通道输入）
    if (processed.channels() == 1) {
        cv::cvtColor(processed, processed, cv::COLOR_GRAY2BGR);
        std::cout << "[DEBUG] Converted grayscale to RGB" << std::endl;
    }
    
    // 简化预处理：使用稳定有效的方法
    cv::Mat temp;
    cv::cvtColor(processed, temp, cv::COLOR_BGR2GRAY);
    
    // 方法1：温和的高斯模糊去噪
    cv::GaussianBlur(temp, temp, cv::Size(5, 5), 1.0);
    
    // 方法2：适度的CLAHE增强对比度
    cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(2.5, cv::Size(8, 8));
    clahe->apply(temp, temp);
    
    // 方法3：全局归一化
    cv::normalize(temp, temp, 0, 255, cv::NORM_MINMAX);
    
    cv::cvtColor(temp, processed, cv::COLOR_GRAY2BGR);
    std::cout << "[DEBUG] Applied optimized preprocessing (Gaussian + CLAHE 2.5 + Normalization)" << std::endl;
    
    // OpenFace需要96×96 RGB输入
    cv::Mat resized;
    cv::resize(processed, resized, cv::Size(96, 96), 0, 0, cv::INTER_CUBIC);
    
    // 创建blob并通过网络前向传播
    // OpenFace参数：缩放到[0,1]，交换R&B通道，不减均值
    cv::Mat blob = cv::dnn::blobFromImage(resized, 1.0/255.0, cv::Size(96, 96),
                                          cv::Scalar(0, 0, 0), true, false);
    faceEmbedder.setInput(blob);
    cv::Mat embedding = faceEmbedder.forward();
    
    // 展平为1D向量（OpenFace输出128维）
    embedding = embedding.reshape(1, 1);
    
    // L2归一化，改善距离度量
    cv::Mat normalized;
    cv::normalize(embedding, normalized, 1.0, 0, cv::NORM_L2);
    
    return normalized;
}

bool FaceProcessor::trainRecognizer()
{
    ensureDatasetDir();
    trainedEmbeddings.clear();
    trainedLabels.clear();
    labels.clear();
    
    if (faceEmbedder.empty()) {
        std::cerr << "[ERROR] Cannot train without the OpenFace embedding model." << std::endl;
        return false;
    }

    int nextId = 0;
    for (auto &personEntry : fs::directory_iterator(datasetDir)) {
        if (!fs::is_directory(personEntry)) continue;
        std::string personName = personEntry.path().filename().u8string();
        if (!isValidPersonName(personName)) {
            std::cerr << "[WARN] Skipping unsafe dataset directory name: "
                      << personName << std::endl;
            continue;
        }
        std::vector<cv::Mat> personEmbeddings;
        int personSamples = 0;
        int sourceSamples = 0;
        for (auto &imgEntry : fs::directory_iterator(personEntry.path())) {
            if (!fs::is_regular_file(imgEntry)) continue;
            
            // 读取图像（支持灰度.pgm文件）
            cv::Mat im = readImageFile(imgEntry.path(), cv::IMREAD_UNCHANGED);
            if (im.empty()) {
                std::cerr << "[WARN] Failed to load: " << imgEntry.path().string() << std::endl;
                continue;
            }
            
            std::cout << "[DEBUG] Training on: " << imgEntry.path().filename() 
                      << " (channels: " << im.channels() << ", size: " << im.cols << "x" << im.rows << ")" << std::endl;
            
            // 使用OpenFace神经网络提取128维特征向量（原始图像）
            cv::Mat embedding = extractEmbedding(im);
            if (embedding.empty()) {
                std::cerr << "[WARN] Empty embedding for: " << imgEntry.path().string() << std::endl;
                continue;
            }
            
            personEmbeddings.push_back(embedding);
            personSamples++;
            sourceSamples++;
            
            // 简化数据增强：只添加水平翻转（最有效且不引入噪声）
            cv::Mat flipped;
            cv::flip(im, flipped, 1);
            cv::Mat emb_flip = extractEmbedding(flipped);
            if (!emb_flip.empty()) {
                personEmbeddings.push_back(emb_flip);
                personSamples++;
            }
        }

        if (sourceSamples < 2) {
            std::cerr << "[WARN] Skipping " << personName
                      << ": at least two valid source images are required." << std::endl;
            continue;
        }

        const int id = nextId++;
        labels[id] = personName;
        for (const cv::Mat& embedding : personEmbeddings) {
            trainedEmbeddings.push_back(embedding);
            trainedLabels.push_back(id);
        }
        std::cout << "[INFO] Loaded " << personSamples << " samples for " << personName << std::endl;
    }
    
    if (trainedEmbeddings.empty() || labels.size() < 2) {
        std::cerr << "[ERROR] At least two classes with two valid images each are required."
                  << std::endl;
        return false;
    }
    
    try {
        // 在特征向量上训练KNN分类器
        cv::Mat trainData;
        cv::vconcat(trainedEmbeddings, trainData);
        cv::Mat labelsInt(trainedLabels);
        cv::Mat labelsMat;
        labelsInt.convertTo(labelsMat, CV_32F);
        
        knnClassifier = cv::ml::KNearest::create();
        knnClassifier->setDefaultK(5);  // AT&T数据集：K=5 效果最佳（每人10张，用一半训练）
        knnClassifier->setIsClassifier(true);
        knnClassifier->setAlgorithmType(cv::ml::KNearest::BRUTE_FORCE);  // 使用暴力搜索保证准确性
        knnClassifier->train(trainData, cv::ml::ROW_SAMPLE, labelsMat);
        
        if (!saveTrainedModel() || !saveLabels()) {
            std::cerr << "[ERROR] Training succeeded, but model persistence failed." << std::endl;
            return false;
        }
        std::cout << "[INFO] Training completed: " << trainedEmbeddings.size() << " samples, " 
                  << labels.size() << " classes" << std::endl;
    } catch (const std::exception &e) {
        std::cerr << "[ERROR] Training failed: " << e.what() << std::endl;
        return false;
    }
    return true;
}

bool FaceProcessor::recognize(const cv::Mat &face, std::string &outName, double &outConf)
{
    // 加载模型（如果尚未加载）
    if (knnClassifier.empty() || trainedEmbeddings.empty()) {
        if (!loadTrainedModel()) return false;
    }
    
    // 使用OpenFace神经网络提取特征向量
    cv::Mat embedding = extractEmbedding(face);
    if (embedding.empty()) return false;
    
    try {
        // 使用KNN查找K=5个最近邻进行投票（针对AT&T数据集优化）
        const int K = std::min(5, static_cast<int>(trainedEmbeddings.size()));
        cv::Mat results, neighborResponses, dists;
        float predicted = knnClassifier->findNearest(embedding, K, results, neighborResponses, dists);
        int predictedLabel = static_cast<int>(predicted);
        
        // 打印所有邻居的距离和标签
        std::cout << "[DEBUG] K=" << K << " nearest neighbors:" << std::endl;
        for (int i = 0; i < K; i++) {
            int neighborLabel = static_cast<int>(neighborResponses.at<float>(0, i));
            float dist = dists.at<float>(0, i);
            std::string neighborName = labels.count(neighborLabel) ? labels[neighborLabel] : "unknown";
            std::cout << "  " << (i+1) << ". " << neighborName 
                      << " (label=" << neighborLabel << ", dist=" << dist << ")" << std::endl;
        }
        
        // 查找最小距离（最佳匹配）
        float minDistance = dists.at<float>(0, 0);
        
        // 计算平均距离
        float avgDistance = 0.0f;
        for (int i = 0; i < K; i++) {
            avgDistance += dists.at<float>(0, i);
        }
        avgDistance /= K;
        
        std::cout << "[INFO] Predicted: " << (labels.count(predictedLabel) ? labels[predictedLabel] : "unknown")
                  << " | Min dist: " << minDistance 
                  << " | Avg dist: " << avgDistance << std::endl;
        
        // AT&T数据集优化阈值
        // AT&T数据集特点：灰度图、固定尺寸、同一人变化较大
        const float DISTANCE_THRESHOLD = 0.7f;  // 针对AT&T数据集的宽松阈值
        
        // 额外检查：最近的2个邻居中至少要有2个是同一人
        int samePersonCount = 0;
        for (int i = 0; i < std::min(2, K); i++) {
            int neighborLabel = static_cast<int>(neighborResponses.at<float>(0, i));
            if (neighborLabel == predictedLabel) {
                samePersonCount++;
            }
        }
        
        std::cout << "[INFO] Same person in top neighbors: " << samePersonCount
                  << "/" << std::min(2, K) << std::endl;
        
        // 使用最小距离计算置信度
        outConf = minDistance;
        
        // 判断规则：距离要小于阈值 且 至少前2个邻居都是同一人
        if (minDistance > DISTANCE_THRESHOLD) {
            std::cout << "[INFO] Rejected - Distance too large (" << minDistance 
                      << " > " << DISTANCE_THRESHOLD << ")" << std::endl;
            return false;
        }
        
        const int requiredMatches = std::min(2, K);
        if (samePersonCount < requiredMatches) {
            std::cout << "[INFO] Rejected - Not enough same-person neighbors (need "
                      << requiredMatches << ", got "
                      << samePersonCount << ")" << std::endl;
            return false;
        }
        
        if (labels.count(predictedLabel)) {
            outName = labels[predictedLabel];
            float similarityScore = std::max(0.0f, 100.0f * (1.0f - minDistance));
            std::cout << "[INFO] ✓ Recognized: " << outName 
                      << " (min: " << minDistance << ", avg: " << avgDistance 
                      << ", similarity score: " << similarityScore << "%)" << std::endl;
            return true;
        }
    } catch (const std::exception &e) {
        std::cerr << "[ERROR] Recognition failed: " << e.what() << std::endl;
        return false;
    }
    return false;
}

bool FaceProcessor::saveTrainedModel()
{
    try {
        cv::FileStorage fs(modelFile.string(), cv::FileStorage::WRITE);
        if (!fs.isOpened()) return false;
        
        cv::Mat trainData;
        cv::vconcat(trainedEmbeddings, trainData);
        cv::Mat labelsInt(trainedLabels);
        cv::Mat labelsMat;
        labelsInt.convertTo(labelsMat, CV_32F);
        
        fs << "embeddings" << trainData;
        fs << "labels" << labelsMat;
        fs.release();
        return true;
    } catch (...) {
        return false;
    }
}

bool FaceProcessor::loadTrainedModel()
{
    try {
        if (!fs::exists(modelFile)) return false;
        
        cv::FileStorage fs(modelFile.string(), cv::FileStorage::READ);
        if (!fs.isOpened()) return false;
        
        cv::Mat trainData, labelsMat;
        fs["embeddings"] >> trainData;
        fs["labels"] >> labelsMat;
        fs.release();
        
        if (trainData.empty() || labelsMat.empty() || trainData.rows != labelsMat.rows) {
            return false;
        }

        cv::Mat labelsFloat;
        labelsMat.convertTo(labelsFloat, CV_32F);
        
        // 重建训练特征向量列表
        trainedEmbeddings.clear();
        trainedLabels.clear();
        for (int i = 0; i < trainData.rows; i++) {
            trainedEmbeddings.push_back(trainData.row(i));
            trainedLabels.push_back(cvRound(labelsFloat.at<float>(i, 0)));
        }
        
        // 重新创建KNN分类器（使用与训练时相同的参数）
        knnClassifier = cv::ml::KNearest::create();
        knnClassifier->setDefaultK(5);  // 与训练时保持一致
        knnClassifier->setIsClassifier(true);
        knnClassifier->setAlgorithmType(cv::ml::KNearest::BRUTE_FORCE);
        knnClassifier->train(trainData, cv::ml::ROW_SAMPLE, labelsFloat);
        
        if (!loadLabels() || labels.size() < 2) {
            std::cerr << "[ERROR] Label mapping is missing or invalid." << std::endl;
            trainedEmbeddings.clear();
            trainedLabels.clear();
            knnClassifier.release();
            return false;
        }
        if (std::any_of(trainedLabels.begin(), trainedLabels.end(), [this](int label) {
                return labels.count(label) == 0;
            })) {
            std::cerr << "[ERROR] Label mapping does not cover all trained samples." << std::endl;
            trainedEmbeddings.clear();
            trainedLabels.clear();
            labels.clear();
            knnClassifier.release();
            return false;
        }
        std::cout << "[INFO] Model loaded: " << trainedEmbeddings.size() << " samples" << std::endl;
        return true;
    } catch (const std::exception &e) {
        std::cerr << "[ERROR] Failed to load model: " << e.what() << std::endl;
        return false;
    }
}
