# MCV

## 概述

MCV 是一个基于 C++20 的图像处理项目，提供 `core`、`imgcodecs`、`imgproc` 三个模块，以及一个命令行工具 `mcv`。

## 构建

```powershell
cmake -S . -B cmake-build-debug -G Ninja
cmake --build cmake-build-debug
```

## 使用

构建完成后可直接运行：

```powershell
cmake-build-debug\apps\mcv.exe open <input>
cmake-build-debug\apps\mcv.exe equalize <input> <output>
cmake-build-debug\apps\mcv.exe dft <input> <output>
cmake-build-debug\apps\mcv.exe dct <input> <output>
cmake-build-debug\apps\mcv.exe linear <input> <output> <alpha> <beta>
cmake-build-debug\apps\mcv.exe stretch <input> <output> [outLow outHigh]
cmake-build-debug\apps\mcv.exe compress <input> <output.{jpg|jpeg}> [quality]
```

常见支持格式：`BMP`、`PBM`、`PGM`、`PPM`、`PNM`（读/写），`JPEG`（写）。

## 说明

- `core`：提供 `Mat` 数据结构。
- `imgcodecs`：提供 `imread` / `imwrite` / `imencode`。
- `imgproc`：提供 `normalize`、`dft`、`dct`、`calcHist`、`equalizeHist`。
- 技术报告见 `REPORT.md`。
