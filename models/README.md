# Model Files / 模型文件

English | 中文

This project uses three pretrained model files. They are not stored in the repo by default. / 本项目使用三个预训练模型文件，默认不随仓库提交。

## Download / 下载

Run the following commands in the `models/` folder. / 在 `models/` 文件夹下执行以下命令：

```bash
curl -L -o deploy.prototxt https://raw.githubusercontent.com/opencv/opencv/master/samples/dnn/face_detector/deploy.prototxt
curl -L -o res10_300x300_ssd_iter_140000_fp16.caffemodel https://github.com/opencv/opencv_3rdparty/raw/dnn_samples_face_detector_20180205_fp16/res10_300x300_ssd_iter_140000_fp16.caffemodel
curl -L -o openface_nn4.small2.v1.t7 https://storage.cmusatyalab.org/openface-models/nn4.small2.v1.t7
```

## Files / 文件说明

- `deploy.prototxt`: Caffe model definition / Caffe 模型结构定义
- `res10_300x300_ssd_iter_140000_fp16.caffemodel`: Caffe weights / Caffe 权重文件
- `openface_nn4.small2.v1.t7`: OpenFace Torch model / OpenFace Torch 模型
