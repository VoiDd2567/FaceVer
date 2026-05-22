$ErrorActionPreference = "Stop"

cmake -S . -B build_cpp -DCMAKE_BUILD_TYPE=Release
cmake --build build_cpp --config Release

Write-Host ""
Write-Host "Built C++ app. Look for facelock_cpp.exe under build_cpp."
