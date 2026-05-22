#pragma once

#include <opencv2/core.hpp>
#include <opencv2/objdetect.hpp>
#if __has_include(<opencv2/objdetect/face.hpp>)
#include <opencv2/objdetect/face.hpp>
#endif

#include <string>
#include <vector>

struct FaceEngineConfig {
    std::string detector_model = "models/face_detection_yunet_2023mar.onnx";
    std::string recognizer_model = "models/face_recognition_sface_2021dec.onnx";
    int max_image_size = 640;
    float score_threshold = 0.9f;
    float nms_threshold = 0.3f;
    int top_k = 5000;
};

class FaceEngine {
public:
    explicit FaceEngine(FaceEngineConfig config);

    std::vector<float> embedImage(const std::string& image_path);
    float cosineDistance(const std::vector<float>& left, const std::vector<float>& right) const;

private:
    FaceEngineConfig config_;
    cv::Ptr<cv::FaceDetectorYN> detector_;
    cv::Ptr<cv::FaceRecognizerSF> recognizer_;

    cv::Mat loadAndPrepareImage(const std::string& image_path) const;
    cv::Mat detectSingleFace(const cv::Mat& image);
    static std::vector<float> normalizeFeature(const cv::Mat& feature);
};
