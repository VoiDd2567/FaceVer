#include "face_engine.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect.hpp>
#if __has_include(<opencv2/objdetect/face.hpp>)
#include <opencv2/objdetect/face.hpp>
#endif

#include <cmath>
#include <stdexcept>

FaceEngine::FaceEngine(FaceEngineConfig config)
    : config_(std::move(config)) {
    detector_ = cv::FaceDetectorYN::create(
        config_.detector_model,
        "",
        cv::Size(320, 320),
        config_.score_threshold,
        config_.nms_threshold,
        config_.top_k
    );
    recognizer_ = cv::FaceRecognizerSF::create(config_.recognizer_model, "");
}

std::vector<float> FaceEngine::embedImage(const std::string& image_path) {
    cv::Mat image = loadAndPrepareImage(image_path);
    cv::Mat face = detectSingleFace(image);

    cv::Mat aligned;
    recognizer_->alignCrop(image, face, aligned);

    cv::Mat feature;
    recognizer_->feature(aligned, feature);
    return normalizeFeature(feature);
}

float FaceEngine::cosineDistance(
    const std::vector<float>& left,
    const std::vector<float>& right
) const {
    if (left.size() != right.size() || left.empty()) {
        throw std::runtime_error("Embedding dimension mismatch");
    }

    float dot = 0.0f;
    for (size_t i = 0; i < left.size(); ++i) {
        dot += left[i] * right[i];
    }
    return 1.0f - dot;
}

cv::Mat FaceEngine::loadAndPrepareImage(const std::string& image_path) const {
    cv::Mat image = cv::imread(image_path, cv::IMREAD_COLOR);
    if (image.empty()) {
        throw std::runtime_error("Could not read image: " + image_path);
    }

    int longest = std::max(image.cols, image.rows);
    if (longest > config_.max_image_size) {
        double scale = static_cast<double>(config_.max_image_size) / longest;
        cv::resize(image, image, cv::Size(), scale, scale, cv::INTER_AREA);
    }
    return image;
}

cv::Mat FaceEngine::detectSingleFace(const cv::Mat& image) {
    detector_->setInputSize(image.size());

    cv::Mat faces;
    detector_->detect(image, faces);

    if (faces.rows == 0) {
        throw std::runtime_error("No face found");
    }
    if (faces.rows > 1) {
        throw std::runtime_error("Multiple faces found");
    }

    return faces.row(0).clone();
}

std::vector<float> FaceEngine::normalizeFeature(const cv::Mat& feature) {
    cv::Mat flat = feature.reshape(1, 1);
    if (flat.empty()) {
        throw std::runtime_error("Empty face embedding");
    }

    std::vector<float> values;
    values.reserve(static_cast<size_t>(flat.cols));

    double norm = 0.0;
    for (int i = 0; i < flat.cols; ++i) {
        float value = flat.at<float>(0, i);
        values.push_back(value);
        norm += static_cast<double>(value) * value;
    }

    norm = std::sqrt(norm);
    if (norm == 0.0) {
        throw std::runtime_error("Zero face embedding");
    }

    for (float& value : values) {
        value = static_cast<float>(value / norm);
    }
    return values;
}
