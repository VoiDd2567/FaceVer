$ErrorActionPreference = "Stop"

New-Item -ItemType Directory -Force -Path models | Out-Null

$files = @(
    @{
        Url = "https://github.com/opencv/opencv_zoo/raw/main/models/face_detection_yunet/face_detection_yunet_2023mar.onnx"
        Out = "models\face_detection_yunet_2023mar.onnx"
    },
    @{
        Url = "https://github.com/opencv/opencv_zoo/raw/main/models/face_recognition_sface/face_recognition_sface_2021dec.onnx"
        Out = "models\face_recognition_sface_2021dec.onnx"
    }
)

foreach ($file in $files) {
    if (-not (Test-Path -LiteralPath $file.Out)) {
        Invoke-WebRequest -Uri $file.Url -OutFile $file.Out
    }
}
