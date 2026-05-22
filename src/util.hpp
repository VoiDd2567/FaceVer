#pragma once

#include <cstddef>
#include <string>
#include <vector>

std::string jsonEscape(const std::string& value);
std::string jsonUnescape(const std::string& value);
std::vector<size_t> parseIndexList(const std::string& value);
std::string getArgValue(int argc, char** argv, const std::string& name, const std::string& fallback);
bool hasArg(int argc, char** argv, const std::string& name);
std::vector<std::string> getRepeatedArgValues(int argc, char** argv, const std::string& name);
