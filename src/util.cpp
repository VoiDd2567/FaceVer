#include "util.hpp"

#include <sstream>
#include <stdexcept>

std::string jsonEscape(const std::string& value) {
    std::string escaped;
    for (char ch : value) {
        if (ch == '\\' || ch == '"') {
            escaped.push_back('\\');
        }
        escaped.push_back(ch);
    }
    return escaped;
}

std::string jsonUnescape(const std::string& value) {
    std::string result;
    bool escaped = false;
    for (char ch : value) {
        if (escaped) {
            result.push_back(ch);
            escaped = false;
        } else if (ch == '\\') {
            escaped = true;
        } else {
            result.push_back(ch);
        }
    }
    return result;
}

std::vector<size_t> parseIndexList(const std::string& value) {
    std::vector<size_t> indexes;
    std::stringstream stream(value);
    std::string item;
    while (std::getline(stream, item, ',')) {
        std::stringstream number_stream(item);
        size_t number = 0;
        if (number_stream >> number) {
            indexes.push_back(number);
        }
    }
    return indexes;
}

std::string getArgValue(
    int argc,
    char** argv,
    const std::string& name,
    const std::string& fallback
) {
    for (int i = 1; i + 1 < argc; ++i) {
        if (argv[i] == name) {
            return argv[i + 1];
        }
    }
    return fallback;
}

bool hasArg(int argc, char** argv, const std::string& name) {
    for (int i = 1; i < argc; ++i) {
        if (argv[i] == name) {
            return true;
        }
    }
    return false;
}

std::vector<std::string> getRepeatedArgValues(int argc, char** argv, const std::string& name) {
    std::vector<std::string> values;
    for (int i = 1; i < argc; ++i) {
        if (argv[i] == name) {
            for (int j = i + 1; j < argc; ++j) {
                std::string value = argv[j];
                if (!value.empty() && value.rfind("--", 0) == 0) {
                    break;
                }
                values.push_back(value);
            }
            break;
        }
    }
    return values;
}
