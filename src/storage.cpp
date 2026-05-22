#include "storage.hpp"
#include "util.hpp"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {
constexpr uint32_t EMBEDDINGS_MAGIC = 0x46434C31; // FCL1
}

FaceStorage::FaceStorage(std::string root)
    : root_(std::move(root)) {}

RegistryData FaceStorage::load() const {
    RegistryData data;
    data.people = loadPeople();
    data.embeddings = loadEmbeddings();
    return data;
}

void FaceStorage::save(const RegistryData& data) const {
    fs::create_directories(root_);
    savePeople(data.people);
    saveEmbeddings(data.embeddings);
}

std::string FaceStorage::peoplePath() const {
    return (fs::path(root_) / "people.json").string();
}

std::string FaceStorage::embeddingsPath() const {
    return (fs::path(root_) / "embeddings.bin").string();
}

std::vector<PersonRecord> FaceStorage::loadPeople() const {
    std::ifstream input(peoplePath());
    if (!input) {
        return {};
    }

    std::stringstream buffer;
    buffer << input.rdbuf();
    std::string json = buffer.str();

    std::vector<PersonRecord> people;
    std::regex person_regex(
        R"json(\{\s*"name"\s*:\s*"((?:\\.|[^"])*)"\s*,\s*"indexes"\s*:\s*\[([^\]]*)\]\s*\})json"
    );
    auto begin = std::sregex_iterator(json.begin(), json.end(), person_regex);
    auto end = std::sregex_iterator();

    for (auto it = begin; it != end; ++it) {
        PersonRecord person;
        person.name = jsonUnescape((*it)[1].str());
        person.indexes = parseIndexList((*it)[2].str());
        people.push_back(std::move(person));
    }
    return people;
}

std::vector<std::vector<float>> FaceStorage::loadEmbeddings() const {
    std::ifstream input(embeddingsPath(), std::ios::binary);
    if (!input) {
        return {};
    }

    uint32_t magic = 0;
    uint32_t count = 0;
    uint32_t dim = 0;
    input.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    input.read(reinterpret_cast<char*>(&count), sizeof(count));
    input.read(reinterpret_cast<char*>(&dim), sizeof(dim));

    if (magic != EMBEDDINGS_MAGIC) {
        throw std::runtime_error("Invalid embeddings.bin magic");
    }

    std::vector<std::vector<float>> embeddings(count, std::vector<float>(dim));
    for (uint32_t i = 0; i < count; ++i) {
        input.read(
            reinterpret_cast<char*>(embeddings[i].data()),
            static_cast<std::streamsize>(sizeof(float) * dim)
        );
    }
    return embeddings;
}

void FaceStorage::savePeople(const std::vector<PersonRecord>& people) const {
    std::ofstream output(peoplePath(), std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Could not write people.json");
    }

    output << "{\n  \"people\": [\n";
    for (size_t i = 0; i < people.size(); ++i) {
        const PersonRecord& person = people[i];
        output << "    {\"name\": \"" << jsonEscape(person.name) << "\", \"indexes\": [";
        for (size_t j = 0; j < person.indexes.size(); ++j) {
            if (j > 0) {
                output << ", ";
            }
            output << person.indexes[j];
        }
        output << "]}";
        if (i + 1 < people.size()) {
            output << ",";
        }
        output << "\n";
    }
    output << "  ]\n}\n";
}

void FaceStorage::saveEmbeddings(const std::vector<std::vector<float>>& embeddings) const {
    std::ofstream output(embeddingsPath(), std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Could not write embeddings.bin");
    }

    uint32_t count = static_cast<uint32_t>(embeddings.size());
    uint32_t dim = count == 0 ? 0 : static_cast<uint32_t>(embeddings.front().size());

    output.write(reinterpret_cast<const char*>(&EMBEDDINGS_MAGIC), sizeof(EMBEDDINGS_MAGIC));
    output.write(reinterpret_cast<const char*>(&count), sizeof(count));
    output.write(reinterpret_cast<const char*>(&dim), sizeof(dim));

    for (const auto& embedding : embeddings) {
        if (embedding.size() != dim) {
            throw std::runtime_error("Embedding dimension mismatch during save");
        }
        output.write(
            reinterpret_cast<const char*>(embedding.data()),
            static_cast<std::streamsize>(sizeof(float) * embedding.size())
        );
    }
}
