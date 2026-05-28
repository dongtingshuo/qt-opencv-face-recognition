# Model Files

This project uses three pretrained model files. They are not stored in the repo by default.

## Download

Run the following in the `models/` folder:

```bash
curl -L -o deploy.prototxt https://raw.githubusercontent.com/opencv/opencv/master/samples/dnn/face_detector/deploy.prototxt
curl -L -o res10_300x300_ssd_iter_140000_fp16.caffemodel https://github.com/opencv/opencv_3rdparty/raw/dnn_samples_face_detector_20180205_fp16/res10_300x300_ssd_iter_140000_fp16.caffemodel
curl -L -o openface_nn4.small2.v1.t7 https://storage.cmusatyalab.org/openface-models/nn4.small2.v1.t7
```

## Files

- `deploy.prototxt` (Caffe model definition)
- `res10_300x300_ssd_iter_140000_fp16.caffemodel` (Caffe weights)
- `openface_nn4.small2.v1.t7` (OpenFace Torch model)
