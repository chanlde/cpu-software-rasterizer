# CPU Software Rasterizer

[![CI](https://github.com/chanlde/cpu-software-rasterizer/actions/workflows/ci.yml/badge.svg)](https://github.com/chanlde/cpu-software-rasterizer/actions/workflows/ci.yml)

一个用于学习现代三维图形管线的 C++20 CPU 软件光栅器。SDL2 只负责
窗口、输入和显示最终像素，Dear ImGui 只负责参数面板；变换、裁剪、
光栅化、深度测试和多重采样均由项目自行实现。

![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)
![CMake](https://img.shields.io/badge/build-CMake-064F8C)
![platform](https://img.shields.io/badge/platform-macOS%20%7C%20Windows%20%7C%20Linux-lightgrey)

## 已实现

- `Vec2/Vec3/Vec4`、`Mat3/Mat4` 和 Model/View/Projection 变换
- 24 顶点、12 三角形且保留硬边法线的索引立方体
- 边函数与重心坐标三角形光栅化
- 透视正确的顶点颜色插值
- 逐像素环境光、平方反比衰减 Lambert 漫反射和 Blinn-Phong 高光
- 顶点法线、逆转置法线变换以及世界坐标/法线的透视正确插值
- 每采样点颜色与 Z-buffer 的 1×、4×、16× MSAA
- Top-left 共享边规则
- 背面剔除开关
- 完整六平面齐次视锥裁剪开关
- 第一人称相机移动、转向、平移和缩放
- 世界坐标轴、线框和包围盒调试显示
- Dear ImGui Inspector 和 CPU 阶段耗时/三角形统计
- 无窗口单元测试、ASan/UBSan 配置和 GitHub Actions CI

## 快速开始

依赖：支持 C++20 的编译器、CMake 3.21+、Ninja 和 SDL2。Dear ImGui
由 CMake 下载固定版本，首次配置需要访问 GitHub。

### macOS

```bash
brew install cmake ninja sdl2
./scripts/run-release.sh
```

脚本会依次配置 Release、并行编译并启动程序；只编译不启动时使用
`./scripts/run-release.sh --build-only`。

### Ubuntu/Debian

```bash
sudo apt-get install cmake ninja-build libsdl2-dev

cmake --preset release
cmake --build --preset release --parallel
./build-release/cg_app
```

### Windows

安装 SDL2 开发包，并让 CMake 能通过 `SDL2_DIR` 找到它：

```powershell
cmake --preset release -DSDL2_DIR=C:/path/to/SDL2/lib/cmake/SDL2
cmake --build --preset release --parallel
./build-release/cg_app.exe
```

## 构建与测试

```bash
# 日常开发与调试器
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug

# 性能测试必须使用 Release
cmake --preset release
cmake --build --preset release --parallel
ctest --preset release

# Clang/GCC 内存和未定义行为检查
cmake --preset sanitizers
cmake --build --preset sanitizers --parallel
ASAN_OPTIONS=detect_leaks=0 ctest --preset sanitizers
```

## 操作

- 鼠标左键拖动：第一人称视角转向
- 鼠标右键或中键拖动：平移相机
- 鼠标滚轮：拉近或拉远相机
- `W/S`：前进/后退
- `A/D`：向左/向右移动
- `←/→`：绕 Y 轴旋转物体
- 右侧 Inspector：编辑物体、相机和光栅化参数
- `Esc`：退出

## 目录结构

```text
include/cg/
├── app/          应用循环接口
├── config/       用户可调配置
├── geometry/     二维几何算法
├── lighting/     点光源、衰减、环境光和 Blinn-Phong 计算
├── math/         向量和矩阵
├── platform/     SDL 窗口与输入
├── rendering/    裁剪、缓冲区、光栅器和统计
├── scene/        相机、网格、顶点和变换
└── ui/           Dear ImGui Inspector

src/              与 include/cg 对应的实现
tests/            math、rendering、scene 无窗口测试
docs/             架构、ADR 和学习路线
.github/workflows 持续集成
```

核心代码构建为不依赖 SDL/ImGui 的 `cg_engine` 静态库，窗口程序和测试
共同复用它。详细依赖规则见[架构说明](docs/architecture.md)，学习顺序见
[三维光栅器路线](docs/3d-rasterizer-learning-roadmap.md)。

## 当前边界

这是教学型光栅器，不是完整 GPU API 实现。目前尚未加入纹理、
OBJ/glTF 模型加载、透明物体排序、阴影、SIMD 或多线程。性能比较必须记录
窗口尺寸、采样数、相机位置和 Release 构建，并结合 Inspector 的阶段耗时。

## 设计参考

- [TinyRenderer](https://github.com/ssloy/tinyrenderer)：保持教学管线直接可读
- [zauonlok/renderer](https://github.com/zauonlok/renderer)：完整软件渲染功能分层
- [SwiftShader architecture](https://github.com/google/swiftshader/blob/master/docs/Index.md)：顶点、图元设置和像素阶段的职责边界

贡献前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。
