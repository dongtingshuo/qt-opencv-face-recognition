/**
 * @file mainwindow.h
 * @brief 主窗口类头文件 - 人脸识别系统GUI界面
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "face_processor.h"   // 人脸处理核心类
#include <QFutureWatcher>      // 异步训练完成通知
#include <QImage>              // Qt图像类
#include <QPixmap>             // Qt像素图类
#include <QString>             // Qt字符串类

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;  // UI类前向声明（由Qt Designer生成）
}
QT_END_NAMESPACE

/**
 * @class MainWindow
 * @brief 主窗口类 - 管理GUI界面和用户交互
 * 
 * 功能模块：
 * 1. 图像加载和显示
 * 2. 人脸检测
 * 3. 数据集管理（批量添加、查看）
 * 4. 模型训练
 * 5. 人脸识别
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT  // Qt元对象宏，启用信号槽机制

public:
    /**
     * @brief 构造函数
     * @param parent 父窗口指针（默认nullptr）
     */
    MainWindow(QWidget *parent = nullptr);
    
    /**
     * @brief 析构函数，释放资源
     */
    ~MainWindow();

private:
    // ========== 成员变量 ==========
    
    Ui::MainWindow *ui;                    // UI对象指针（Qt Designer生成）
    FaceProcessor processor;                // 人脸处理核心对象
    QFutureWatcher<bool> trainingWatcher;   // 后台训练任务
    cv::Mat currentImage;                   // 当前加载的图像（OpenCV格式）
    std::vector<cv::Rect> lastFaces;        // 最近一次检测到的人脸位置列表
    int trainingPersonCount = 0;
    int trainingSampleCount = 0;
    
    // ========== 私有辅助函数 ==========
    
    /**
     * @brief OpenCV Mat 转 QImage
     * @param mat OpenCV图像矩阵
     * @return QImage对象
     */
    QImage matToQImage(const cv::Mat &mat);
    
    /**
     * @brief 更新系统状态面板信息
     * 显示数据集统计、模型状态、最后操作等信息
     */
    void updateStatusPanel();

private slots:
    // ========== Qt信号槽函数 ==========
    // 函数名格式：on_控件名_信号名()
    // Qt会自动连接这些槽函数到对应控件的信号
    
    /**
     * @brief 加载图像按钮点击槽函数
     * 打开文件对话框，加载用户选择的图像
     */
    void on_loadButton_clicked();
    
    /**
     * @brief 检测人脸按钮点击槽函数
     * 使用ResNet-10 SSD检测当前图像中的人脸
     */
    void on_detectButton_clicked();
    
    /**
     * @brief 批量添加按钮点击槽函数
     * 批量导入多张图片到数据集
     */
    void on_batchAddButton_clicked();
    
    /**
     * @brief 查看数据集按钮点击槽函数
     * 显示数据集统计信息并可打开文件夹
     */
    void on_viewDatasetButton_clicked();
    
    /**
     * @brief 训练模型按钮点击槽函数
     * 提取特征向量并训练KNN分类器
     */
    void on_trainButton_clicked();

    /**
     * @brief Handle completion of the background training task.
     */
    void onTrainingFinished();
    
    /**
     * @brief 识别人脸按钮点击槽函数
     * 识别检测到的人脸并显示结果
     */
    void on_recognizeButton_clicked();
};

#endif // MAINWINDOW_H
