/**
 * @file mainwindow.cpp
 * @brief 主窗口类实现文件 - GUI界面控制和用户交互
 */

#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QFileDialog>       // 文件选择对话框
#include <QMessageBox>       // 消息提示框
#include <QPushButton>       // 按钮控件
#include <QDebug>            // 调试输出
#include <QDir>              // 目录操作
#include <QStringList>       // 字符串列表
#include <QDesktopServices>  // 打开系统文件浏览器
#include <QFile>             // Unicode-safe image loading
#include <QUrl>              // URL处理
#include <QtConcurrent/QtConcurrentRun>

static cv::Mat readImageFile(const QString &path, int flags = cv::IMREAD_COLOR)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};

    const QByteArray bytes = file.readAll();
    if (bytes.isEmpty()) return {};
    const auto *first = reinterpret_cast<const unsigned char *>(bytes.constData());
    const std::vector<unsigned char> encoded(first, first + bytes.size());
    return cv::imdecode(encoded, flags);
}

/**
 * @brief OpenCV Mat 转 QImage 的辅助函数
 * 
 * @param mat OpenCV图像矩阵（BGR格式）
 * @return QImage Qt图像对象，用于在GUI中显示
 * 
 * 支持的格式：
 * - CV_8UC3: 8位3通道彩色图（BGR） → RGB888
 * - CV_8UC1: 8位单通道灰度图 → Grayscale8
 * - CV_8UC4: 8位4通道图（BGRA） → ARGB32
 */
static QImage cvMatToQImage(const cv::Mat &mat)
{
    if (mat.empty()) return QImage();
    
    // 3通道彩色图像（BGR格式）
    if (mat.type() == CV_8UC3) {
        cv::Mat rgb;
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);  // BGR转RGB
        return QImage(rgb.data, rgb.cols, rgb.rows, 
                     static_cast<int>(rgb.step), QImage::Format_RGB888).copy();
    } 
    // 单通道灰度图像
    else if (mat.type() == CV_8UC1) {
        return QImage(mat.data, mat.cols, mat.rows, 
                     static_cast<int>(mat.step), QImage::Format_Grayscale8).copy();
    } 
    // 4通道BGRA图像
    else if (mat.type() == CV_8UC4) {
        return QImage(mat.data, mat.cols, mat.rows, 
                     static_cast<int>(mat.step), QImage::Format_ARGB32).copy();
    }
    
    return QImage();
}

/**
 * @brief 构造函数 - 初始化主窗口
 * @param parent 父窗口指针
 */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)   // 创建UI对象
{
    ui->setupUi(this);  // 初始化UI界面
    
    // Qt的自动信号槽连接机制：
    // 槽函数命名为 on_控件名_信号名() 时，Qt会自动连接
    // 例如：on_loadButton_clicked() 会自动连接到 loadButton 的 clicked 信号
    
    // 初始化界面状态：禁用某些按钮，直到加载图像后才启用
    ui->detectButton->setEnabled(false);      // 检测按钮（需要先加载图像）
    ui->recognizeButton->setEnabled(false);   // 识别按钮（需要先检测人脸）

    connect(
        &trainingWatcher,
        &QFutureWatcher<bool>::finished,
        this,
        &MainWindow::onTrainingFinished);
    
    // 更新状态面板，显示已有的数据集和模型状态
    updateStatusPanel();
    
    qDebug() << "MainWindow 初始化完成";
}

/**
 * @brief 析构函数 - 清理资源
 */
MainWindow::~MainWindow()
{
    trainingWatcher.waitForFinished();
    delete ui;
}

/**
 * @brief 更新系统状态面板信息
 * 
 * 功能：
 * 1. 统计数据集人数和图片数量
 * 2. 显示模型训练状态
 * 3. 显示最后一次操作信息
 */
void MainWindow::updateStatusPanel()
{
    // 添加空指针检查
    if (!ui || !ui->datasetInfoLabel || !ui->modelStatusLabel) {
        return;
    }
    
    // 统计数据集信息
    int personCount = 0;
    int imageCount = 0;
    
    try {
        QString datasetPath = QString::fromStdString(processor.getDatasetDir());
        QDir datasetDir(datasetPath);
        
        if (datasetDir.exists()) {
            QStringList personDirs = datasetDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
            personCount = personDirs.size();
            
            // 统计每个人的图片数量
            QStringList imageFilters;
            imageFilters << "*.png" << "*.jpg" << "*.jpeg" << "*.bmp" << "*.pgm";
            
            for (const QString &personName : personDirs) {
                QDir personDir(datasetDir.absoluteFilePath(personName));
                imageCount += personDir.entryList(imageFilters, QDir::Files).size();
            }
        }
    } catch (...) {
        // 捕获任何异常，避免崩溃
        qDebug() << "更新状态面板时出错";
        return;
    }
    
    // 更新数据集信息
    ui->datasetInfoLabel->setText(QString("数据集：%1人 | %2张图片")
                                  .arg(personCount)
                                  .arg(imageCount));
    
    // 更新模型状态
    if (processor.isTrained()) {
        ui->modelStatusLabel->setText("模型状态：已训练");
    } else {
        ui->modelStatusLabel->setText("模型状态：未训练");
    }
}

/**
 * @brief 【槽函数】加载图像按钮点击事件
 * 
 * 功能：
 * 1. 打开文件选择对话框
 * 2. 读取用户选择的图像文件
 * 3. 在左侧输入图像区域显示
 * 4. 启用"检测人脸"按钮
 */
void MainWindow::on_loadButton_clicked()
{
    qDebug() << "加载图像按钮被点击";
    
    QString homePath = QDir::homePath();
    qDebug() << "起始目录:" << homePath;
    
    // 使用原生对话框
    QString file = QFileDialog::getOpenFileName(
        this, 
        QString::fromUtf8("打开图像"), 
        homePath,
        QString::fromUtf8("图像文件 (*.png *.jpg *.jpeg *.bmp *.pgm);;所有文件 (*)"),
        nullptr,
        QFileDialog::DontUseNativeDialog);
    
    qDebug() << "选择的文件:" << file;
    
    if (file.isEmpty()) {
        qDebug() << "用户取消了文件选择";
        return;
    }
    
    currentImage = readImageFile(file);
    if (currentImage.empty()) {
        QMessageBox::warning(this, QString::fromUtf8("加载图像"), QString::fromUtf8("加载图像失败！"));
        return;
    }
    
    QImage q = cvMatToQImage(currentImage);
    if (q.isNull()) return;
    
    ui->inputLabel->setPixmap(QPixmap::fromImage(q).scaled(ui->inputLabel->size(), Qt::KeepAspectRatio));
    ui->processedLabel->clear();
    ui->processedLabel->setText(QString::fromUtf8("处理图像"));
    lastFaces.clear();
    ui->resultLabel->setText(QString::fromUtf8("识别结果：-"));
    
    ui->detectButton->setEnabled(true);
    ui->recognizeButton->setEnabled(false);
    
    // 更新状态面板
    ui->lastOperationLabel->setText("最后操作：已加载图像");
    updateStatusPanel();
}

void MainWindow::on_detectButton_clicked()
{
    if (currentImage.empty()) return;
    
    lastFaces = processor.detectFaces(currentImage);
    
    cv::Mat disp = currentImage.clone();
    for (auto &r: lastFaces) cv::rectangle(disp, r, cv::Scalar(0,255,0), 2);
    QImage q = cvMatToQImage(disp);
    ui->processedLabel->setPixmap(QPixmap::fromImage(q).scaled(ui->processedLabel->size(), Qt::KeepAspectRatio));
    
    if (lastFaces.empty()) {
        ui->resultLabel->setText("未检测到人脸");
        ui->recognizeButton->setEnabled(false);
        ui->lastOperationLabel->setText("最后操作：未检测到人脸");
    } else {
        ui->resultLabel->setText(QString("检测到 %1 张人脸").arg((int)lastFaces.size()));
        ui->recognizeButton->setEnabled(true);
        ui->lastOperationLabel->setText(QString("最后操作：检测到%1张人脸").arg((int)lastFaces.size()));
    }
    updateStatusPanel();
}

void MainWindow::on_trainButton_clicked()
{
    // 检查数据集目录是否存在且有数据
    QString datasetPath = "faces_dataset";
    QDir datasetDir(datasetPath);
    
    if (!datasetDir.exists()) {
        QMessageBox::warning(this, "训练模型", "数据集为空！\n请先添加人脸样本。");
        return;
    }
    
    // 统计具有足够图片的人数和样本数
    QStringList personDirs = datasetDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    int validPersonCount = 0;
    int totalSamples = 0;
    const QStringList imageFilters = {
        "*.png", "*.jpg", "*.jpeg", "*.bmp", "*.pgm"
    };

    for (const QString &person : personDirs) {
        if (!FaceProcessor::isValidPersonName(person.toStdString())) {
            continue;
        }
        QDir personDir(datasetPath + "/" + person);
        const int sampleCount = personDir.entryList(imageFilters, QDir::Files).count();
        if (sampleCount >= 2) {
            ++validPersonCount;
            totalSamples += sampleCount;
        }
    }

    if (validPersonCount < 2) {
        QMessageBox::warning(
            this,
            "训练模型",
            QString("数据集样本不足！\n当前有效类别: %1，样本: %2\n"
                    "至少需要 2 人且每人至少 2 张图片；建议每人 3–5 张以上。")
                .arg(validPersonCount)
                .arg(totalSamples));
        return;
    }

    // 后台训练，避免长时间阻塞界面事件循环。
    trainingPersonCount = validPersonCount;
    trainingSampleCount = totalSamples;
    ui->centralwidget->setEnabled(false);
    ui->trainButton->setEnabled(false);
    ui->trainButton->setText("训练中...");
    ui->resultLabel->setText("正在训练模型，请稍候...");

    trainingWatcher.setFuture(QtConcurrent::run([this]() {
        return processor.trainRecognizer();
    }));
}

void MainWindow::onTrainingFinished()
{
    const bool ok = trainingWatcher.result();
    ui->centralwidget->setEnabled(true);
    ui->trainButton->setEnabled(true);
    ui->trainButton->setText("训练模型");

    if (ok) {
        ui->resultLabel->setText(
            QString("训练完成！%1 人，%2 个样本")
                .arg(trainingPersonCount)
                .arg(trainingSampleCount));
        QMessageBox::information(this, "训练模型",
            QString("训练完成！模型已保存。\n\n数据统计：\n- 人数: %1\n- 样本数: %2\n\n现在可以加载新图片进行识别测试。")
                .arg(trainingPersonCount)
                .arg(trainingSampleCount));
        ui->lastOperationLabel->setText("最后操作：训练完成");
    } else {
        ui->resultLabel->setText("训练失败");
        QMessageBox::warning(this, "训练模型", "训练失败！\n可能原因：\n- 样本数据格式错误\n- 模型文件缺失\n- 神经网络加载失败");
        ui->lastOperationLabel->setText("最后操作：训练失败");
    }
    updateStatusPanel();
}

void MainWindow::on_batchAddButton_clicked()
{
    qDebug() << "批量添加按钮被点击";
    QString name = ui->nameLineEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::information(this, QString::fromUtf8("批量添加"), QString::fromUtf8("请先在文本框中输入姓名！"));
        return;
    }
    if (!FaceProcessor::isValidPersonName(name.toStdString())) {
        QMessageBox::warning(
            this,
            QString::fromUtf8("批量添加"),
            QString::fromUtf8(
                "姓名不能使用路径分隔符、控制字符、Windows 保留名称，"
                "也不能以点号或空格结尾。"));
        return;
    }
    
    qDebug() << "准备打开文件选择对话框...";
    QStringList files = QFileDialog::getOpenFileNames(
        this,
        QString::fromUtf8("选择多张人脸图片"),
        QDir::homePath(),
        QString::fromUtf8("图像文件 (*.png *.jpg *.jpeg *.bmp *.pgm);;所有文件 (*)"),
        nullptr,
        QFileDialog::DontUseNativeDialog);
    
    qDebug() << "选择的文件数量:" << files.count();
    
    if (files.isEmpty()) return;
    
    int successCount = 0;
    int failCount = 0;
    
    for (const QString &file : files) {
        cv::Mat img = readImageFile(file);
        if (img.empty()) {
            failCount++;
            continue;
        }
        
        auto faces = processor.detectFaces(img);
        if (faces.empty()) {
            failCount++;
            continue;
        }
        
        cv::Mat face = img(faces[0]).clone();
        if (processor.saveFaceToDataset(face, name.toStdString())) {
            successCount++;
        } else {
            failCount++;
        }
    }
    
    QString result = QString::fromUtf8("批量添加完成！\n\n成功: %1 张\n失败: %2 张")
        .arg(successCount).arg(failCount);
    
    if (successCount > 0) {
        ui->resultLabel->setText(QString::fromUtf8("已为 %1 添加 %2 个样本").arg(name).arg(successCount));
        ui->nameLineEdit->clear();
    }
    
    QMessageBox::information(this, QString::fromUtf8("批量添加"), result);
    
    // 更新状态面板
    ui->lastOperationLabel->setText(QString("最后操作：添加%1张图片").arg(successCount));
    updateStatusPanel();
}

void MainWindow::on_viewDatasetButton_clicked()
{
    QString datasetPath = "faces_dataset";
    QDir datasetDir(datasetPath);
    
    if (!datasetDir.exists() || datasetDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty()) {
        QMessageBox::information(this, "查看数据集", "数据集为空！\n还没有添加任何人脸样本。");
        return;
    }
    
    // 统计数据集信息
    QStringList personDirs = datasetDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    QString info = "数据集内容：\n\n";
    int totalSamples = 0;
    
    for (const QString &person : personDirs) {
        QDir personDir(datasetPath + "/" + person);
        int count = personDir.entryList(QStringList() << "*.png" << "*.jpg" << "*.jpeg" << "*.bmp" << "*.pgm", QDir::Files).count();
        totalSamples += count;
        info += QString("• %1: %2 个样本\n").arg(person).arg(count);
    }
    
    info += QString("\n总计: %1 人，%2 个样本").arg(personDirs.count()).arg(totalSamples);
    
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("数据集信息");
    msgBox.setText(info);
    msgBox.setIcon(QMessageBox::Information);
    msgBox.addButton("确定", QMessageBox::AcceptRole);
    QPushButton *openBtn = msgBox.addButton("打开数据集文件夹", QMessageBox::ActionRole);
    
    msgBox.exec();
    
    if (msgBox.clickedButton() == openBtn) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QDir::currentPath() + "/" + datasetPath));
    }
    
    // 更新状态面板
    ui->lastOperationLabel->setText("最后操作：查看数据集");
    updateStatusPanel();
}

void MainWindow::on_recognizeButton_clicked()
{
    if (currentImage.empty() || lastFaces.empty()) return;
    
    cv::Mat face = currentImage(lastFaces[0]).clone();
    std::string name;
    double distance;
    bool ok = processor.recognize(face, name, distance);
    
    if (ok) {
        // 将距离映射为便于展示的启发式相似度分数；它不是校准概率。
        const double similarityScore = std::max(0.0, 100.0 * (1.0 - distance));
        ui->resultLabel->setText(
            QString::fromUtf8("识别结果：%1 (相似度分数: %2%)")
                .arg(QString::fromStdString(name))
                .arg(similarityScore, 0, 'f', 1));
        // 在图像上标注识别结果
        cv::Mat disp = currentImage.clone();
        cv::rectangle(disp, lastFaces[0], cv::Scalar(0,255,0), 2);
        std::string label = name + " " + std::to_string(static_cast<int>(similarityScore)) + "%";
        cv::putText(disp, label, cv::Point(lastFaces[0].x, lastFaces[0].y - 10), 
                    cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0,255,0), 2);
        QImage q = cvMatToQImage(disp);
        ui->processedLabel->setPixmap(QPixmap::fromImage(q).scaled(ui->processedLabel->size(), Qt::KeepAspectRatio));
        ui->lastOperationLabel->setText(QString("最后操作：识别为%1").arg(QString::fromStdString(name)));
    } else {
        ui->resultLabel->setText(QString::fromUtf8("识别结果：未知人脸（置信度过低或未训练）"));
        ui->lastOperationLabel->setText("最后操作：识别失败");
    }
    updateStatusPanel();
}
