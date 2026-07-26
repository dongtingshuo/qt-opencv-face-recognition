/**
 * @file face_processor.h
 * @brief 人脸处理核心类头文件
 * 
 * 该类封装了基于深度学习的人脸检测、特征提取和识别功能
 * 使用 OpenCV DNN 模块加载预训练的神经网络模型
 */

#ifndef FACE_PROCESSOR_H
#define FACE_PROCESSOR_H

#include <string>
#include <vector>
#include <map>
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>       // OpenCV 深度神经网络模块
#include <opencv2/ml.hpp>        // OpenCV 机器学习模块（KNN分类器）
#include <filesystem>

namespace fs = std::filesystem;

/**
 * @class FaceProcessor
 * @brief 人脸处理类，提供检测、训练、识别功能
 */
class FaceProcessor {
public:
    /**
     * @brief 构造函数，初始化神经网络模型
     * 
     * 加载 Caffe ResNet-10 人脸检测模型和 OpenFace 特征提取模型
     */
    FaceProcessor();

    /**
     * @brief Validate a dataset label for safe cross-platform directory use.
     * @param name Proposed person name.
     * @return true when the name can be used as a dataset directory.
     */
    static bool isValidPersonName(const std::string &name);
    
    /**
     * @brief 使用 DNN 检测图像中的所有人脸
     * @param img 输入图像（BGR格式）
     * @return 检测到的人脸矩形框列表
     */
    std::vector<cv::Rect> detectFaces(const cv::Mat &img);
    
    /**
     * @brief 保存人脸样本到数据集
     * @param face 人脸图像
     * @param name 人名标签
     * @return 是否保存成功
     */
    bool saveFaceToDataset(const cv::Mat &face, const std::string &name);
    
    /**
     * @brief 训练识别模型（提取特征向量并训练KNN分类器）
     * @return 是否训练成功
     */
    bool trainRecognizer();
    
    /**
     * @brief 识别人脸
     * @param face 待识别的人脸图像
     * @param outName 输出识别到的人名
     * @param outConf 输出最近邻距离（越小越相似，不是校准概率）
     * @return 是否识别成功
     */
    bool recognize(const cv::Mat &face, std::string &outName, double &outConf);
    
    /**
     * @brief 获取数据集目录路径
     * @return 数据集目录路径字符串
     */
    std::string getDatasetDir() const { return datasetDir.string(); }
    
    /**
     * @brief 检查模型是否已训练
     * @return 如果KNN分类器已训练返回true，否则返回false
     */
    bool isTrained() const { 
        return knnClassifier != nullptr && !trainedEmbeddings.empty(); 
    }

private:
    // ========== 深度学习模型 ==========
    cv::dnn::Net faceDetector;   // Caffe ResNet-10 SSD 人脸检测器
    cv::dnn::Net faceEmbedder;   // OpenFace 神经网络（特征提取）
    cv::Ptr<cv::ml::KNearest> knnClassifier;  // K近邻分类器（K=5）
    
    // ========== 数据路径 ==========
    fs::path datasetDir;         // 数据集目录（faces_dataset/）
    fs::path modelFile;          // 训练模型保存路径（embeddings.yml）
    fs::path labelsFile;         // 标签文件路径（labels.txt）
    
    // ========== 训练数据 ==========
    std::map<int, std::string> labels;           // ID到人名的映射
    std::vector<cv::Mat> trainedEmbeddings;      // 所有训练样本的特征向量（128维）
    std::vector<int> trainedLabels;              // 对应的标签ID
    
    // ========== 私有辅助函数 ==========
    
    /**
     * @brief 从文件加载标签映射
     * @return 是否加载成功
     */
    bool loadLabels();
    
    /**
     * @brief 保存标签映射到文件
     * @return 是否保存成功
     */
    bool saveLabels();
    
    /**
     * @brief 确保数据集目录存在
     */
    void ensureDatasetDir();
    
    /**
     * @brief 使用 OpenFace 神经网络提取人脸特征向量
     * @param face 人脸图像
     * @return 128维L2归一化特征向量
     */
    cv::Mat extractEmbedding(const cv::Mat &face);
    
    /**
     * @brief 从文件加载已训练的模型
     * @return 是否加载成功
     */
    bool loadTrainedModel();
    
    /**
     * @brief 保存训练好的模型到文件
     * @return 是否保存成功
     */
    bool saveTrainedModel();
};

#endif // FACE_PROCESSOR_H
