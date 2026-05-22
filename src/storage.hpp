#pragma once

#include <string>
#include <vector>

struct PersonRecord {
    std::string name;
    std::vector<size_t> indexes;
};

struct RegistryData {
    std::vector<PersonRecord> people;
    std::vector<std::vector<float>> embeddings;
};

class FaceStorage {
public:
    explicit FaceStorage(std::string root);

    RegistryData load() const;
    void save(const RegistryData& data) const;

private:
    std::string root_;

    std::string peoplePath() const;
    std::string embeddingsPath() const;

    std::vector<PersonRecord> loadPeople() const;
    std::vector<std::vector<float>> loadEmbeddings() const;
    void savePeople(const std::vector<PersonRecord>& people) const;
    void saveEmbeddings(const std::vector<std::vector<float>>& embeddings) const;
};
