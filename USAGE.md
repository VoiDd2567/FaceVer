# GFaceVer Usage

## Setup

```powershell
.\download_models.ps1
.\build_cpp.ps1
```

If OpenCV is not found automatically:

```powershell
cmake -S . -B build_cpp -DOpenCV_DIR=C:\opencv\build
cmake --build build_cpp --config Release
```

## Start Server

```powershell
build_cpp\Release\facelock_cpp.exe --storage-path data server --host 127.0.0.1 --port 8765
```

## Train

```powershell
build_cpp\Release\facelock_cpp.exe --storage-path data register --name user_001 --images photos\1.jpg photos\2.jpg
```

## Identify

```powershell
build_cpp\Release\facelock_cpp.exe --storage-path data identify --image photos\9.jpg
```

## Use From Another Project

Start GFaceVer:

```powershell
build_cpp\Release\facelock_cpp.exe --storage-path data server --host 127.0.0.1 --port 8765
```

Then your project should call:

```text
POST http://127.0.0.1:8765/identify
```

with JSON:

```json
{"image_path":"C:\\path\\to\\photo.jpg"}
```

Response is plain text:

```text
user_001
```

or:

```text
Unknown
```
