# GFaceVer

GFaceVer is a lightweight C++ face recognition backend built with OpenCV YuNet and OpenCV SFace.

It can register people from face photos, store local face embeddings, and identify a new face as either a known name or `Unknown`. The app can run as a CLI tool or as a persistent local HTTP server so other desktop, web, camera, or hardware-button projects can integrate with it.

## Features

- Fast C++ face recognition backend
- OpenCV YuNet face detection
- OpenCV SFace face embeddings
- Local JSON and binary embedding storage
- CLI commands for training and identification
- Persistent local HTTP server for external apps
- Clean machine-readable output: person name or `Unknown`
- No Python, DeepFace, TensorFlow, SQL database, or bundled web UI

## Repository Description

Use this text for the GitHub repo description:

```text
Lightweight C++ face recognition backend using OpenCV YuNet and SFace, with CLI and local HTTP API for reusable app integration.
```

## Requirements

- Windows, Linux, or macOS with a C++17 compiler
- CMake
- OpenCV built with `core`, `imgproc`, `imgcodecs`, `objdetect`, and `dnn`

On Windows, install OpenCV and pass its build folder to CMake if needed:

```powershell
cmake -S . -B build_cpp -DOpenCV_DIR=C:\opencv\build
```

## Download Models

```powershell
.\download_models.ps1
```

This downloads:

```text
models/face_detection_yunet_2023mar.onnx
models/face_recognition_sface_2021dec.onnx
```

The model files are ignored by Git because they are downloaded assets.

## Build

```powershell
.\build_cpp.ps1
```

Or manually:

```powershell
cmake -S . -B build_cpp -DOpenCV_DIR=C:\opencv\build
cmake --build build_cpp --config Release
```

## CLI Usage

Train a person:

```powershell
build_cpp\Release\facelock_cpp.exe register --name Ivan --images photos\1.jpg photos\2.jpg
```

Identify a face:

```powershell
build_cpp\Release\facelock_cpp.exe identify --image photos\test.jpg
```

Output:

```text
Ivan
```

or:

```text
Unknown
```

List registered people:

```powershell
build_cpp\Release\facelock_cpp.exe list
```

## Server Usage

Start the local server:

```powershell
build_cpp\Release\facelock_cpp.exe server --host 127.0.0.1 --port 8765
```

Identify:

```powershell
curl -X POST http://127.0.0.1:8765/identify -H "Content-Type: application/json" -d "{\"image_path\":\"C:\\path\\to\\photo.jpg\"}"
```

Train:

```powershell
curl -X POST http://127.0.0.1:8765/train -H "Content-Type: application/json" -d "{\"name\":\"Ivan\",\"image_paths\":[\"C:\\path\\to\\1.jpg\",\"C:\\path\\to\\2.jpg\"]}"
```

## Storage

By default, registered face data is stored in:

```text
data/
  people.json
  embeddings.bin
```

This folder is ignored by Git because it can contain private biometric data.

Use a custom storage folder:

```powershell
build_cpp\Release\facelock_cpp.exe --storage-path my_data register --name Ivan --images photos\1.jpg
```

## Integration

For future projects, keep GFaceVer as the standalone recognition backend. Build your own UI or hardware controller separately, then communicate with GFaceVer through the local HTTP API.

Recommended architecture:

```text
Your app / camera / button -> GFaceVer HTTP server -> name or Unknown
```

## Limitations

This is not hardware-backed biometric security. Recognition can fail with bad lighting, blur, side angles, low-quality cameras, or similar-looking people. For real security, add liveness detection and anti-spoofing checks. Use face data only with consent.
