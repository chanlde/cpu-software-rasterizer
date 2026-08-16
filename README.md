# CPU Software Rasterizer

这是一个使用 C++20 编写的 CPU 软件光栅化器。SDL2 只负责创建窗口、接收输入和显示 CPU Framebuffer；多边形变换、包围盒、扫描线填充和超采样抗锯齿都由本项目自己完成。

## 功能

- `Vec2` 二维向量和 `Mat3` 齐次变换矩阵
- 平移、旋转、缩放以及绕任意点变换
- 多边形包围盒和重心计算
- CPU Framebuffer
- 扫描线多边形填充
- 1、4、16 样本超采样抗锯齿
- 线框、包围盒和菜单调试显示
- 鼠标滚轮缩放、键盘旋转

## macOS 编译

先安装依赖：

```bash
brew install sdl2 cmake ninja
```

Apple Silicon Mac：

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=/opt/homebrew
cmake --build build --parallel
./build/cg_app
```

Intel Mac 通常使用：

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=/usr/local
cmake --build build --parallel
./build/cg_app
```

## Windows 编译

在本项目当前环境中：

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DSDL2_DIR=E:/SDL/lib/cmake/SDL2
cmake --build build --parallel
./build/cg_app.exe
```

## 目录结构

```text
include/    头文件和数学/渲染接口
src/        C++ 实现
third_party/第三方库（当前示例不依赖 GLM）
```

