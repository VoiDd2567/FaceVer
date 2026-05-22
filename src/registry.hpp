#pragma once

#include "face_engine.hpp"
#include "storage.hpp"

#include <string>
#include <vector>

class FaceRegistry {
public:
    FaceRegistry(std::string storage_path, FaceEngineConfig engine_config, float threshold);

    void registerPerson(const std::string& name, const std::vector<std::string>& image_paths);
    std::string identify(const std::string& image_path);
    std::vector<std::string> listPeople() const;

private:
    FaceEngine engine_;
    FaceStorage storage_;
    RegistryData data_;
    float threshold_;

    PersonRecord* findPerson(const std::string& name);
};
