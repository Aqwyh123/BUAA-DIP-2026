# MCV 技术报告

## 1. 项目概述

MCV 是一个基于 C++20 的图像处理项目，目标是提供一套轻量、可扩展的图像数据结构、图像编解码能力和基础图像处理算法，并配套一个命令行工具用于快速验证功能。

项目由三个核心模块组成：

- `core`：基础数据结构与通用内存管理。
- `imgcodecs`：图像读取与写出。
- `imgproc`：直方图、归一化、频域/变换处理。

同时，`apps/mcv` 提供了一个 CLI 程序，便于在命令行中执行常见处理流程。

## 2. 构建系统

### 2.1 顶层配置

顶层 `CMakeLists.txt` 指定：

- CMake 最低版本：`3.20`
- 语言标准：`C++20`
- 编译约束：关闭编译器扩展，开启较严格的告警策略
- 测试支持：使用 `enable_testing()`
- 子目录：`modules` 与 `apps`

### 2.2 构建目标

主要目标如下：

- `mcv_core`
- `mcv_imgcodecs`
- `mcv_imgproc`
- `mcv`
- 测试程序：
  - `mcv_test_imgcodecs_grfmt_bmp`
  - `mcv_test_imgcodecs_grfmt_pxm`
  - `mcv_test_imgcodecs_grfmt_jpeg`
  - `mcv_test_imgproc_core`

### 2.3 构建命令

```powershell
cmake -S . -B cmake-build-debug -G Ninja
cmake --build cmake-build-debug
```

构建完成后，CLI 可执行文件位于：

```powershell
cmake-build-debug\apps\mcv.exe
```

## 3. 目录与模块结构

### 3.1 目录概览

- `modules/core`
  - `include/core/mat.hpp`
  - `src/mat.cpp`
- `modules/imgcodecs`
  - `include/imgcodecs/imgcodecs.hpp`
  - `src/loadsave.cpp`
  - `src/grfmt_bmp.cpp`
  - `src/grfmt_jpeg.cpp`
  - `src/grfmt_pxm.cpp`
- `modules/imgproc`
  - `include/imgproc/imgproc.hpp`
  - `src/histogram.cpp`
  - `src/transform.cpp`
- `apps`
  - `main.cpp`

### 3.2 依赖关系

依赖链大致为：

`core` → `imgcodecs` / `imgproc` → `mcv` CLI

其中：

- `imgcodecs` 依赖 `core`
- `imgproc` 依赖 `core`
- CLI 依赖 `imgproc` 与 `imgcodecs`

## 4. 核心数据结构：`Mat`

### 4.1 作用

`Mat` 是项目中的基础图像容器，用于存储二维图像数据及其类型信息。

### 4.2 支持能力

`Mat` 支持：

- 深度：`DEPTH_8U`、`DEPTH_16U`、`DEPTH_32F`
- 通道数：`1` 或 `3`
- 访问接口：`rows()`、`cols()`、`channels()`、`size()`、`empty()`
- 数据访问：`at<T>()`、`set<T>()`、`data()`
- 数据类型转换：`convertTo()`

### 4.3 存储方式

`Mat` 采用连续字节缓冲区保存像素数据，并在对象内部记录：

- 行数
- 列数
- 通道数
- 深度
- 像素字节数组

这种设计便于在图像处理步骤之间直接传递数据，也便于编解码模块进行读写。

## 5. 图像编解码模块：`imgcodecs`

### 5.1 公共接口

`imgcodecs` 对外提供三个核心接口：

- `mcv::Mat imread(const std::string& filename, int flags = IMREAD_COLOR_BGR)`
- `bool imwrite(const std::string& filename, const Mat& img, const std::vector<int>& params = {})`
- `bool imencode(const std::string& ext, const Mat& img, std::vector<std::uint8_t>& buf, const std::vector<int>& params = {})`

### 5.2 读取模式

当前公开的读取标志包括：

- `IMREAD_GRAYSCALE`
- `IMREAD_COLOR_BGR`
- `IMREAD_COLOR`
- `IMREAD_ANYDEPTH`
- `IMREAD_ANYCOLOR`
- `IMREAD_UNCHANGED`

### 5.3 格式支持

项目支持以下格式：

- 读取：`BMP`、`PBM/PGM/PPM/PNM`
- 写出：`BMP`、`JPEG`、`PBM`、`PGM`、`PPM`、`PNM`

### 5.4 分发方式

编解码层采用按格式分发的设计：

- `BMP` 由专门的 BMP 解码/编码实现处理
- `JPEG` 由专门的 JPEG Baseline 编码器处理
- `PXM` 系列由统一的 PNM/PBM/PGM/PPM 处理路径覆盖

这种分层方式使新格式扩展更清晰：只需新增对应的解码器/编码器实现，并在分发入口处接入即可。

### 5.5 JPEG 编码器

JPEG 编码器为零外部依赖的纯 C++ Baseline DCT 实现：

- BGR → YCbCr 色彩空间转换与 4:2:0 色度子采样
- 8×8 二维 Type-II DCT（可分离实现）
- 标准 JPEG 量化表，支持按质量参数缩放
- Zigzag 扫描与 Huffman 编码（DC: DPCM，AC: 游程编码）

编码参数支持：

- `IMWRITE_JPEG_QUALITY` —— 质量等级 0–100，默认 95
- `IMWRITE_JPEG_OPTIMIZE` —— 通过两遍编码自动计算最优 Huffman 表
- `imencode` —— 内存编码接口，将 Mat 直接压缩为 JPEG 字节流

## 6. 图像处理模块：`imgproc`

### 6.1 公共接口

`imgproc` 暴露的主要接口为：

- `std::vector<Histogram> calcHist(const Mat& src)`
- `void equalizeHist(const Mat& src, Mat& dst)`
- `void normalize(const Mat& src, Mat& dst, double alpha = 1.0, double beta = 0.0, int normType = NORM_L2)`
- `void dft(const Mat& src, Mat& dst)`
- `void dct(const Mat& src, Mat& dst)`

### 6.2 `calcHist`

`calcHist` 用于统计图像直方图。项目中其返回类型为 256 桶的数组集合，适配 8 位灰度路径的统计需求。

### 6.3 `equalizeHist`

`equalizeHist` 用于灰度图像的直方图均衡化处理，核心目标是提升图像在灰度分布上的对比度。

### 6.4 `normalize`

`normalize` 提供归一化和范围缩放能力，支持 `NORM_L2` 与 `NORM_MINMAX` 两类处理模式。CLI 中的 `stretch` 命令使用的是 `NORM_MINMAX` 路径。

### 6.5 `dft` 与 `dct`

`dft` 和 `dct` 用于频域分析与变换显示。CLI 中对这两个函数的结果做了可视化映射：

- `dft` 输出复数频谱
- `dct` 输出变换系数

## 7. CLI 工具 `mcv`

### 7.1 命令入口

CLI 程序位于 `apps/main.cpp`，用于将库功能以命令方式暴露出来。

### 7.2 命令列表

```powershell
mcv open <input>
mcv equalize <input> <output>
mcv dft <input> <output>
mcv dct <input> <output>
mcv linear <input> <output> <alpha> <beta>
mcv stretch <input> <output> [outLow outHigh]
mcv compress <input> <output.{jpg|jpeg}> [quality]
```

也支持别名：

- `dft` / `fourier`
- `dct` / `cosine`

### 7.3 命令行为

- `open`：读取图像并打印基本信息（行数、列数、通道数、像素数）
- `equalize`：对输入图像执行直方图均衡化并输出结果
- `dft`：执行离散傅里叶变换并保存可视化结果
- `dct`：执行离散余弦变换并保存可视化结果
- `linear`：执行线性亮度/对比度变换，参数为 `alpha` 和 `beta`
- `stretch`：执行强度拉伸，支持可选输出区间 `outLow`、`outHigh`
- `compress`：将输入图像以 JPEG 格式压缩输出，可指定 quality（0–100，默认 95）

### 7.4 错误处理

CLI 统一采用异常捕获与返回码机制：

- 参数数量不足时打印帮助信息并返回非零状态
- 图像加载失败时输出错误信息
- 运行时异常统一输出到标准错误流

## 8. 测试覆盖

项目提供了按模块划分的测试程序：

- `mcv_test_imgcodecs_grfmt_bmp`
- `mcv_test_imgcodecs_grfmt_pxm`
- `mcv_test_imgcodecs_grfmt_jpeg`
- `mcv_test_imgproc_core`

### 8.1 测试关注点

- BMP 读写路径
- PXM 系列格式读写路径
- JPEG 编码
- 图像处理基础函数的正确性
- CLI 依赖模块的集成行为

### 8.2 测试命令

```powershell
ctest --test-dir cmake-build-debug --output-on-failure
```
