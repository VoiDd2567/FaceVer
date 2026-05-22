#include "face_engine.hpp"
#include "http_server.hpp"
#include "registry.hpp"
#include "util.hpp"

#include <iostream>
#include <stdexcept>

namespace {

void printUsage() {
    std::cout
        << "FaceLock C++\n\n"
        << "Commands:\n"
        << "  facelock_cpp server --port 8765\n"
        << "  facelock_cpp register --name Ivan --images photos/1.jpg photos/2.jpg\n"
        << "  facelock_cpp identify --image photos/9.jpg\n"
        << "  facelock_cpp list\n\n"
        << "Options:\n"
        << "  --storage-path data\n"
        << "  --detector-model models/face_detection_yunet_2023mar.onnx\n"
        << "  --recognizer-model models/face_recognition_sface_2021dec.onnx\n"
        << "  --threshold 0.363\n"
        << "  --max-image-size 640\n";
}

FaceRegistry makeRegistry(int argc, char** argv) {
    FaceEngineConfig config;
    config.detector_model = getArgValue(argc, argv, "--detector-model", config.detector_model);
    config.recognizer_model = getArgValue(argc, argv, "--recognizer-model", config.recognizer_model);
    config.max_image_size = std::stoi(getArgValue(argc, argv, "--max-image-size", "640"));
    config.score_threshold = std::stof(getArgValue(argc, argv, "--score-threshold", "0.9"));
    config.nms_threshold = std::stof(getArgValue(argc, argv, "--nms-threshold", "0.3"));
    config.top_k = std::stoi(getArgValue(argc, argv, "--top-k", "5000"));

    std::string storage_path = getArgValue(argc, argv, "--storage-path", "data");
    float threshold = std::stof(getArgValue(argc, argv, "--threshold", "0.363"));
    return FaceRegistry(storage_path, config, threshold);
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2 || hasArg(argc, argv, "--help") || hasArg(argc, argv, "-h")) {
        printUsage();
        return 0;
    }

    std::string command = argv[1];

    try {
        FaceRegistry registry = makeRegistry(argc, argv);

        if (command == "server") {
            std::string host = getArgValue(argc, argv, "--host", "127.0.0.1");
            int port = std::stoi(getArgValue(argc, argv, "--port", "8765"));
            runHttpServer(registry, host, port);
            return 0;
        }

        if (command == "register") {
            std::string name = getArgValue(argc, argv, "--name", "");
            if (name.empty()) {
                name = getArgValue(argc, argv, "--person-id", "");
            }
            std::vector<std::string> images = getRepeatedArgValues(argc, argv, "--images");
            registry.registerPerson(name, images);
            std::cout << "{\"ok\":true,\"name\":\"" << jsonEscape(name)
                      << "\",\"images\":" << images.size() << "}\n";
            return 0;
        }

        if (command == "identify") {
            std::string image = getArgValue(argc, argv, "--image", "");
            if (image.empty()) {
                throw std::runtime_error("--image is required");
            }
            std::cout << registry.identify(image) << "\n";
            return 0;
        }

        if (command == "list") {
            std::vector<std::string> people = registry.listPeople();
            std::cout << "{\"people\":[";
            for (size_t i = 0; i < people.size(); ++i) {
                if (i > 0) {
                    std::cout << ",";
                }
                std::cout << "\"" << jsonEscape(people[i]) << "\"";
            }
            std::cout << "]}\n";
            return 0;
        }

        printUsage();
        return 2;
    } catch (const std::exception& exc) {
        std::cerr << "Error: " << exc.what() << "\n";
        if (command == "identify") {
            std::cout << "Unknown\n";
            return 0;
        }
        return 1;
    }
}
