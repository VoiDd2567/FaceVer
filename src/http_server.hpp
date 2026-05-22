#pragma once

#include "registry.hpp"

#include <string>

void runHttpServer(FaceRegistry& registry, const std::string& host, int port);
