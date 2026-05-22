# GFaceVer AI Instructions

GFaceVer is a portable C++ face recognition backend intended to be reused by other projects.

## What This Module Does

GFaceVer can:

- Train/register a person from one or more face photos.
- Store local face embeddings in `data/`.
- Identify a new photo.
- Return only the person's name or `Unknown`.
- Run as a persistent local HTTP server for fast camera/button integrations.
- Act as the recognition backend for any project-specific UI.

## Runtime Stack

GFaceVer uses:

- C++17
- OpenCV YuNet for face detection
- OpenCV SFace for face embeddings
- ONNX models downloaded into `models/`
- Local storage generated in `data/`

It does not use DeepFace or TensorFlow.

## Important Files

```text
models/README.md                     Model notes
src/                                 C++ source code
CMakeLists.txt                       Build config
build_cpp.ps1                        Build helper
download_models.ps1                  Downloads YuNet and SFace ONNX models
README.md                            GitHub-facing documentation
```

Generated/local files that should not be committed:

```text
build_cpp/
bin/
opencv_bin/
data/
models/*.onnx
```

## How To Start The Server

Build first, then keep this process open:

```powershell
build_cpp\Release\facelock_cpp.exe --storage-path data server --host 127.0.0.1 --port 8765
```

## HTTP API

Health:

```text
GET http://127.0.0.1:8765/health
```

Response:

```text
OK
```

Identify:

```text
POST http://127.0.0.1:8765/identify
Content-Type: application/json

{"image_path":"C:\\path\\to\\photo.jpg"}
```

Response:

```text
Ivan
```

or:

```text
Unknown
```

Train:

```text
POST http://127.0.0.1:8765/train
Content-Type: application/json

{
  "name": "Ivan",
  "image_paths": [
    "C:\\path\\to\\1.jpg",
    "C:\\path\\to\\2.jpg"
  ]
}
```

Response:

```json
{"ok":true}
```

## CLI Usage

From inside `GFaceVer` after building:

```powershell
build_cpp\Release\facelock_cpp.exe --storage-path data register --name Ivan --images photos\1.jpg photos\2.jpg
build_cpp\Release\facelock_cpp.exe --storage-path data identify --image photos\9.jpg
build_cpp\Release\facelock_cpp.exe --storage-path data list
```

## Integration Rule

Future apps should usually not spawn `facelock_cpp.exe identify` for every camera shot. They should:

1. Start `facelock_cpp.exe server` once.
2. Send each camera photo path to `/identify`.
3. Read the plain text response.

This keeps the process warm and avoids repeated startup overhead.

## Web/UI Rule

GFaceVer intentionally does not include a web app. Each new project should create its own UI and communicate with GFaceVer through the HTTP API.

Recommended pattern:

```text
Project UI / camera app -> GFaceVer HTTP server -> name or Unknown
```

For browser-based projects, create a small backend in that project that calls:

```text
POST http://127.0.0.1:8765/identify
POST http://127.0.0.1:8765/train
```

## Build

If source changes, rebuild with:

```powershell
.\build_cpp.ps1
```

If CMake cannot find OpenCV, configure manually:

```powershell
cmake -S . -B build_cpp -DOpenCV_DIR=C:\opencv\build
cmake --build build_cpp --config Release
```

Then copy the built executable into `bin/` only for local packaging if needed:

```powershell
Copy-Item build_cpp\Release\facelock_cpp.exe bin\facelock_cpp.exe -Force
```

## Performance Notes

For fastest recognition:

- Keep the server running.
- Use images around 640px on the longest side.
- Use good lighting.
- Keep one face centered.
- Avoid blurry photos.

## Safety

GFaceVer is not hardware-backed biometric security. It can make mistakes. Use face data only with consent.
