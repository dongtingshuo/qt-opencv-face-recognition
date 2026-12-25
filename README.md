# Face Recognition with Qt and OpenCV / Qt + OpenCV 人脸识别

[![CI](https://github.com/dongtingshuo/qt-opencv-face-recognition/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/dongtingshuo/qt-opencv-face-recognition/actions/workflows/ci.yml)
[![Docs](https://github.com/dongtingshuo/qt-opencv-face-recognition/actions/workflows/docs.yml/badge.svg?branch=main)](https://github.com/dongtingshuo/qt-opencv-face-recognition/actions/workflows/docs.yml)
[![Language: C++17](https://img.shields.io/badge/language-C%2B%2B17-315b4a.svg)](CMakeLists.txt)
[![License: MIT](https://img.shields.io/badge/license-MIT-315b4a.svg)](LICENSE)
[![Framework: Qt](https://img.shields.io/badge/framework-Qt-41CD52.svg)](CMakeLists.txt)
[![Library: OpenCV](https://img.shields.io/badge/library-OpenCV-5C3EE8.svg)](CMakeLists.txt)
[![CMake build](https://img.shields.io/badge/CMake-build-064F8C?logo=cmake&logoColor=white)](CMakeLists.txt)

![Detection](https://img.shields.io/badge/Detection-ResNet--10%20SSD-334155?style=flat)
![Embeddings](https://img.shields.io/badge/Embeddings-OpenFace-334155?style=flat)
![Classifier](https://img.shields.io/badge/Classifier-KNN-334155?style=flat)
![Scope](https://img.shields.io/badge/Scope-Educational%20prototype-64748b?style=flat)
[![Tests](https://img.shields.io/badge/Tests-CTest%20%2F%20unittest-334155?style=flat)](.github/workflows/ci.yml)
[![CI runner](https://img.shields.io/badge/CI%20runner-Linux-334155?style=flat)](.github/workflows/ci.yml)

[English](#english) | [中文](#中文)

A C++17 desktop demonstration of face detection and closed-set face recognition using Qt Widgets, OpenCV DNN, OpenFace embeddings, and K-nearest neighbours.

基于 C++17、Qt Widgets、OpenCV DNN、OpenFace 特征与 K 近邻分类器的人脸检测和闭集人脸识别桌面演示项目。

![Face-recognition application showing the source image, detected face, recognition result, and dataset status](assets/screenshot-1.png)

> Scope / 适用范围：this is an educational prototype, not a biometric identity, access-control, or safety system. Accuracy depends on the dataset, capture conditions, thresholds, and model files; the repository does not make production-accuracy claims. / 本项目是教学原型，不适用于生物身份认证、门禁或安全关键场景。准确率受数据集、采集条件、阈值和模型文件影响，仓库不作生产级准确率承诺。

## English

### Features

- ResNet-10 SSD face detection through OpenCV DNN.
- 128-dimensional OpenFace embeddings with L2 normalization.
- Closed-set KNN classification with distance and neighbour-consistency rejection.
- Dataset import, model training, persistence, and recognition in a Qt Widgets UI.
- Background training so the event loop remains responsive.
- Unicode-safe image paths and cross-platform-safe dataset labels.
- AT&T/ORL dataset helper with archive validation and path-traversal protection.

### Requirements

- CMake 3.16 or newer
- C++17 compiler
- Qt 5.15+ or Qt 6 with Widgets and Concurrent
- OpenCV 4.x with `dnn`, `imgcodecs`, `imgproc`, and `ml`
- Python 3.8+ only when using the optional dataset helper

### Models

The three runtime model files are intentionally not committed. Download them by following [models/README.md](models/README.md). The application starts without models so the interface can be inspected, but detection, training, and recognition require all three files.

Model files are third-party artifacts and are not covered by this repository's MIT license. Review their upstream terms before redistribution.

### Build and run

```bash
cmake -S . -B build
cmake --build build --parallel
```

Run the generated executable:

```bash
./build/qt_face_recognition.app/Contents/MacOS/qt_face_recognition  # macOS
./build/qt_face_recognition                                         # Linux
```

On Windows, run `build\qt_face_recognition.exe`. If Qt or OpenCV is outside the default search path, pass their installation prefixes through `CMAKE_PREFIX_PATH`.

### Dataset

To download and arrange the optional AT&T/ORL teaching dataset:

```bash
python3 download_dataset.py
```

The helper writes under the repository directory regardless of the shell's current directory. Review the dataset's upstream terms and obtain consent before adding identifiable images.

Training requires at least two valid identities with at least two source images per identity; three to five or more varied images are recommended. The displayed similarity score is a heuristic derived from nearest-neighbour distance, not a calibrated probability.

### Tests

```bash
python3 -m unittest discover -s tests -p 'test_*.py'
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The current automated suite checks archive path-traversal rejection and cross-platform dataset-name validation. Model quality still requires the separately downloaded models and representative, consented image data.

### Runtime data

`faces_dataset/` contains source images plus the generated `embeddings.yml` and `labels.txt`. These files are ignored by Git. Back them up explicitly and treat them as sensitive biometric-derived data.

### Documentation

- [Model acquisition and provenance](models/README.md)
- [Data persistence](数据持久化说明.md)
- [Code-comment guide](代码注释说明.md)
- [Historical comment-review report](注释检查报告.md)
- [Security and privacy policy](SECURITY.md)

## 中文

### 功能

- 通过 OpenCV DNN 使用 ResNet-10 SSD 检测人脸。
- 提取并 L2 归一化 128 维 OpenFace 特征。
- 使用带距离阈值和近邻一致性约束的闭集 KNN 分类。
- 在 Qt Widgets 界面中完成数据导入、训练、持久化和识别。
- 在后台执行训练，避免训练期间阻塞界面事件循环。
- 支持 Unicode 图像路径，并校验跨平台安全的数据集标签。
- AT&T/ORL 数据集辅助脚本包含压缩包完整性检查与路径穿越防护。

### 环境要求

- CMake 3.16 或更高版本
- 支持 C++17 的编译器
- Qt 5.15+ 或 Qt 6（Widgets、Concurrent）
- OpenCV 4.x（需包含 `dnn`、`imgcodecs`、`imgproc` 和 `ml`）
- 仅在使用数据集脚本时需要 Python 3.8+

### 模型与构建

仓库不提交三个运行模型，请按 [models/README.md](models/README.md) 下载。缺少模型时应用仍可启动以查看界面，但检测、训练和识别不可用。模型属于第三方资产，不适用本仓库的 MIT 许可，重新分发前必须核对上游条款。

```bash
cmake -S . -B build
cmake --build build --parallel
```

若 Qt 或 OpenCV 不在默认搜索路径，请通过 `CMAKE_PREFIX_PATH` 传入安装前缀。

### 数据与隐私

```bash
python3 download_dataset.py
```

脚本始终在仓库目录写入 `faces_dataset/`。训练图像、`embeddings.yml` 和 `labels.txt` 均已加入 `.gitignore`，但仍应作为敏感的人脸及生物特征衍生数据限制访问、单独备份，并在获得授权后使用。AT&T/ORL 数据集也受其上游使用条款约束。

训练至少需要 2 个有效身份，且每人至少 2 张源图像；建议每人提供 3–5 张以上、采集条件有变化的图像。界面显示的“相似度分数”由最近邻距离启发式映射而来，不是校准后的概率。

### 测试

```bash
python3 -m unittest discover -s tests -p 'test_*.py'
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## License / 许可

MIT. See [LICENSE](LICENSE). Third-party datasets and model files retain their own terms. / 本项目代码采用 MIT 许可；第三方数据集和模型文件仍适用各自条款。

[Documentation source / 文档统一来源](docs/DOCUMENTATION_SOURCE.md)
