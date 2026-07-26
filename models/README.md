# Model Files / 模型文件

English | 中文

This project uses three pretrained model files. They are not stored in the repository. Run these commands from the repository root. / 本项目使用三个预训练模型文件，仓库不包含这些文件。请在仓库根目录执行下列命令。

## Download / 下载

```bash
curl --fail --location --output models/deploy.prototxt \
  https://raw.githubusercontent.com/opencv/opencv/4.x/samples/dnn/face_detector/deploy.prototxt
curl --fail --location --output models/res10_300x300_ssd_iter_140000_fp16.caffemodel \
  https://github.com/opencv/opencv_3rdparty/raw/dnn_samples_face_detector_20180205_fp16/res10_300x300_ssd_iter_140000_fp16.caffemodel
curl --fail --location --output models/openface_nn4.small2.v1.t7 \
  https://storage.cmusatyalab.org/openface-models/nn4.small2.v1.t7
```

## Files / 文件说明

- `deploy.prototxt`: Caffe model definition / Caffe 模型结构定义
- `res10_300x300_ssd_iter_140000_fp16.caffemodel`: Caffe weights / Caffe 权重文件
- `openface_nn4.small2.v1.t7`: OpenFace Torch model / OpenFace Torch 模型

## Verification and licensing / 校验与许可

The URLs above are the upstream project locations, but remote files can change. For reproducible releases, mirror approved artifacts internally and record their SHA-256 digests in release documentation. Do not commit model binaries to this repository. / 上述地址来自上游项目，但远程文件可能变化。正式发布时应在受控位置保存经批准的模型，并在发布文档中记录 SHA-256；请勿将模型二进制提交到本仓库。

OpenCV detector files and the OpenFace model remain subject to their respective upstream licenses and terms. The repository's MIT license covers only this project's original code and documentation. / OpenCV 检测器文件和 OpenFace 模型仍受各自上游许可与条款约束；本仓库 MIT 许可仅覆盖项目原创代码与文档。
