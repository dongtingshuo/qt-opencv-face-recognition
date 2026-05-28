# Face Recognition (Qt + OpenCV + DNN)

**English | 中文**

## Overview / 项目简介

**EN**: A Qt + OpenCV desktop app for face detection and recognition, built for a Digital Image & Machine Vision course. It uses a DNN detector (ResNet-10 SSD) and OpenFace embeddings, then recognizes faces with an optimized KNN classifier.

**中文**：基于 Qt + OpenCV 的桌面人脸识别应用，面向《数字图像与机器视觉》课程实验。使用 ResNet-10 SSD 进行人脸检测、OpenFace 提取特征，结合优化的 KNN 完成人脸识别。

![Main UI and recognition workflow](assets/screenshot-1.png)

**EN**: Main UI with detection and recognition workflow.

**中文**：主界面与人脸检测、识别流程展示。

## Features / 核心特性

**EN**
- DNN face detection (Caffe ResNet-10 SSD)
- OpenFace 128-D embedding with L2 normalization
- KNN (K=5) with distance threshold and voting safeguard
- Optimized preprocessing (Gaussian + CLAHE + normalization)
- GUI workflow for dataset management, training, and inference
- Persistent dataset/model caching between launches

**中文**
- DNN 人脸检测（Caffe ResNet-10 SSD）
- OpenFace 128 维特征提取与 L2 归一化
- KNN（K=5）+ 阈值过滤 + 投票一致性约束
- 预处理优化（高斯去噪 + CLAHE + 归一化）
- GUI 完整流程：数据集管理、训练、识别
- 支持数据和模型持久化自动加载

## Requirements / 环境要求

- Qt 5/6 (Qt Creator recommended)
- OpenCV 4.x with `dnn` and `ml` modules
- C++17 compiler
- macOS / Linux / Windows

## Project Structure / 项目结构

```
.
├── face_processor.h/.cpp   # Core DNN + KNN logic
├── mainwindow.*            # Qt GUI
├── models/                 # DNN model files (downloaded)
├── download_dataset.py     # AT&T (ORL) dataset downloader
└── README.md
```

More docs / 更多文档：
- 代码注释说明.md
- 数据持久化说明.md
- 注释检查报告.md

## Models / 模型文件

**EN**: Model files are **not stored in the repo by default**. Follow [models/README.md](models/README.md) to download them.

**中文**：模型文件默认**不随仓库提交**，请阅读 [models/README.md](models/README.md) 下载。

## Dataset / 数据集

**EN**: Use the AT&T (ORL) dataset downloader:

```bash
python3 download_dataset.py
```

**中文**：使用 AT&T (ORL) 数据集下载脚本：

```bash
python3 download_dataset.py
```

## Build & Run / 构建运行

**Qt Creator (recommended)**
1. Open `CMakeLists.txt`
2. Configure a Qt Kit with OpenCV
3. Build & Run

**CLI (optional)**
```bash
cmake -S . -B build
cmake --build build --target final_test -j 4

./build/final_test.app/Contents/MacOS/final_test  # macOS
./build/final_test                                # Linux/Windows
```

## Usage / 使用流程

**EN**
1. Download dataset or add your own images.
2. Click **Train** to build the KNN model.
3. Load an image, detect a face, then recognize it.

**中文**
1. 下载数据集或添加自定义图片。
2. 点击“训练模型”。
3. 加载图片 → 检测人脸 → 识别人脸。

## Persistence / 数据持久化

**EN**: The app stores `faces_dataset/`, `embeddings.yml`, and `labels.txt` in the working directory. If you change the working directory (e.g., Qt Creator build output), these files move with it.

**中文**：数据集与模型文件保存在运行目录（工作目录）下，包括 `faces_dataset/`、`embeddings.yml` 和 `labels.txt`。在 Qt Creator 中切换构建目录会导致保存路径变化。

## License / 许可

MIT License. See [LICENSE](LICENSE).

## Acknowledgements / 致谢

- OpenCV DNN face detector (ResNet-10 SSD)
- OpenFace embedding model
- AT&T (ORL) face dataset
