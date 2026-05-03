# MCV

## 1. 项目概述

本项目是一个基于 C++20 的灰度图像处理实现，功能包括：

1. 图像打开
2. 直方图均衡
3. 灰度线性变化
4. 灰度拉伸

## 2. 工程结构

项目按职责拆分为两层。

- `apps/`：命令行工具
- `modules/core/`：基础数据结构与数值变换
- `modules/imgcodecs/`：图像读写
- `modules/imgproc/`：图像处理算法

## 3. 核心数据结构

### 3.1 `mcv::Mat`

`Mat` 是项目统一图像容器，表示二维单通道 8 位灰度图像。

主要接口：

- 构造与状态：`Mat(rows, cols)`、`rows()`、`cols()`、`size()`、`empty()`
- 像素访问：`at(row,col)`、`set(row,col,val)`、`data()`
- 强度变换：`convertTo(...)`

## 4. 功能实现

### 4.1 图像读写（`imgcodecs`）

主要接口：

- `mcv::Mat imread(const std::string& filename, int flags = ...)`
- `bool imwrite(const std::string& filename, const Mat& img, const std::vector<int>& params = {})`

支持格式：

- 读取：PBM / PGM / PPM（`P1`~`P6`）
- 写出：按扩展名输出 `.pbm` / `.pgm` / `.ppm`

### 4.2 直方图处理（`imgproc`）

主要接口：

- `Histogram calcHist(const Mat& src)`
- `void equalizeHist(const Mat& src, Mat& dst)`

### 4.3 灰度线性变化与拉伸（`core`）

主要接口：

- `Mat::convertTo(Mat& dst, int rtype, double alpha, double beta)`
- `normalize(const Mat& src, Mat& dst, double alpha, double beta, int normType)`

## 5. 命令行流程

入口文件 `apps/main.cpp` 支持命令：

- `open`
- `equalize`
- `linear`
- `stretch`

## 6. 测试情况

测试目录：`modules/imgproc/test`

覆盖内容：

- 灰度线性变化
- 灰度拉伸
- 直方图均衡
- PBM/PGM/PPM 读写校验
