# Contributing

Thanks for improving the CPU software rasterizer. Keep changes focused on the
graphics learning goals and preserve the visible CPU pipeline.

## Local checks

Install SDL2, CMake and Ninja, then run:

```bash
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```

For memory and undefined-behavior checks with Clang or GCC:

```bash
cmake --preset sanitizers
cmake --build --preset sanitizers --parallel
ctest --preset sanitizers
```

## Change guidelines

- Add or update a focused test when changing math, clipping or rasterization.
- Keep SDL and Dear ImGui outside `cg_engine`.
- Measure performance changes in Release mode and describe the scene, window
  size and sample count used for comparison.
- Avoid mixing mechanical formatting, architectural moves and behavior changes
  in one commit.
- Use the repository `.clang-format` for edited C++ files.
