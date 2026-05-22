#include "registry.hpp"

#include <limits>
#include <stdexcept>

FaceRegistry::FaceRegistry(
    std::string storage_path,
    FaceEngineConfig engine_config,
    float threshold
)
    : engine_(std::move(engine_config)),
      storage_(std::move(storage_path)),
      data_(storage_.load()),
      threshold_(threshold) {}

void FaceRegistry::registerPerson(
    const std::string& name,
    const std::vector<std::string>& image_paths
) {
    if (name.empty()) {
        throw std::runtime_error("name is required");
    }
    if (image_paths.empty()) {
        throw std::runtime_error("at least one image is required");
    }

    PersonRecord* person = findPerson(name);
    if (person == nullptr) {
        data_.people.push_back(PersonRecord{name, {}});
        person = &data_.people.back();
    }

    for (const std::string& image_path : image_paths) {
        std::vector<float> embedding = engine_.embedImage(image_path);
        if (!data_.embeddings.empty() && embedding.size() != data_.embeddings.front().size()) {
            throw std::runtime_error("embedding dimension mismatch");
        }
        data_.embeddings.push_back(std::move(embedding));
        person->indexes.push_back(data_.embeddings.size() - 1);
    }

    storage_.save(data_);
}

std::string FaceRegistry::identify(const std::string& image_path) {
    if (data_.people.empty() || data_.embeddings.empty()) {
        return "Unknown";
    }

    std::vector<float> probe;
    try {
        probe = engine_.embedImage(image_path);
    } catch (...) {
        return "Unknown";
    }

    std::string best_name;
    float best_distance = std::numeric_limits<float>::max();

    for (const PersonRecord& person : data_.people) {
        for (size_t index : person.indexes) {
            if (index >= data_.embeddings.size()) {
                continue;
            }
            float distance = engine_.cosineDistance(probe, data_.embeddings[index]);
            if (distance < best_distance) {
                best_distance = distance;
                best_name = person.name;
            }
        }
    }

    if (!best_name.empty() && best_distance <= threshold_) {
        return best_name;
    }
    return "Unknown";
}

std::vector<std::string> FaceRegistry::listPeople() const {
    std::vector<std::string> people;
    people.reserve(data_.people.size());
    for (const PersonRecord& person : data_.people) {
        people.push_back(person.name);
    }
    return people;
}

PersonRecord* FaceRegistry::findPerson(const std::string& name) {
    for (PersonRecord& person : data_.people) {
        if (person.name == name) {
            return &person;
        }
    }
    return nullptr;
}
