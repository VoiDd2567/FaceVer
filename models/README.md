# Models

Download these OpenCV Zoo ONNX models into this folder:

```text
face_detection_yunet_2023mar.onnx
face_recognition_sface_2021dec.onnx
```

Expected files:

```text
models/
  face_detection_yunet_2023mar.onnx
  face_recognition_sface_2021dec.onnx
```

The C++ app uses OpenCV's `cv::FaceDetectorYN` and `cv::FaceRecognizerSF` APIs.
