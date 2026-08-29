# Project Architecture

## Requirements

Functional requirements:

- Keep the complete CPU 3D pipeline visible and editable for learning.
- Render indexed meshes with model, view and projection transforms.
- Expose object, camera and rasterizer parameters through Dear ImGui.
- Keep the 2D algorithms available while the project transitions to 3D.

Non-functional requirements:

- Favor clear ownership and dependency direction over framework complexity.
- Keep graphics algorithms independent of SDL and Dear ImGui.
- Keep naming predictable and make files discoverable by domain.
- Preserve fast local builds and window-free unit tests.

The program is a local, single-threaded teaching application. It has no network,
authentication or persistent-data boundary. The relevant failure modes are SDL
initialization failure, invalid dimensions, invalid camera parameters,
degenerate geometry and out-of-bounds rasterization.

## Module Layout

```mermaid
flowchart TD
    Entry["app\nmain + Application"] --> Config["config\nsettings"]
    Entry --> Platform["platform\nSDL display + input"]
    Entry --> UI["ui\nDear ImGui Inspector"]
    Entry --> Scene["scene\ncamera + mesh + transforms"]
    Entry --> Lighting["lighting\nper-pixel Blinn-Phong lighting"]
    Entry --> Rendering["rendering\nCPU renderer + buffers"]
    UI --> Config
    UI --> Scene
    Platform --> Rendering
    Rendering --> Config
    Rendering --> Geometry["geometry\n2D bounds + polygons"]
    Rendering --> Scene
    Rendering --> Lighting
    Geometry --> Math["math\nVec + Mat"]
    Scene --> Config
    Scene --> Math
```

## Directory Convention

```text
include/cg/<module>/   Public project headers
src/<module>/          Implementations mirroring header modules
tests/<module>/        Tests grouped by the behavior under test
docs/adr/              Decisions that constrain future structure
```

File names use `snake_case`. Dimensional suffixes are separated (`camera_3d`,
`transform_2d`), while established graphics names such as `vec3` and `mat4`
remain unchanged. Project includes always use the stable public prefix:

```cpp
#include "cg/math/vec3.h"
#include "cg/rendering/rasterizer.h"
```

## Dependency Rules

1. `math` has no project dependencies.
2. `geometry` depends only on `math`.
3. `scene` depends on `math` and small configuration types.
4. `rendering` may consume scene data but never SDL or Dear ImGui.
5. `lighting` depends only on math and contains light data and equations.
6. `platform` owns SDL resources and presentation only.
7. `ui` edits state but does not perform rasterization.
8. `app` is the composition root and coordinates all modules.

The `cg_engine` static library contains geometry, scene and rendering code.
`cg_app` adds SDL, Dear ImGui and the application loop. Window-free tests link
against `cg_engine`, so core sources are declared once in CMake.

## Frame Flow

1. `Input` collects SDL events and forwards them to Dear ImGui.
2. `Application` converts uncaptured viewport input into object/camera changes.
3. The model, view and projection matrices transform mesh vertices.
4. `SoftwareRenderer` transforms positions and normals, then clips and
   projects the mesh into the left render viewport.
5. The triangle rasterizer performs per-sample coverage, perspective-correct
   attribute interpolation, per-pixel lighting and per-sample depth testing.
6. Multisample colors resolve into the displayable framebuffer.
7. `Display` uploads the CPU framebuffer to an SDL texture.
8. `EditorUi` draws the Inspector before presentation.

## Trade-offs and Risks

- A module-per-domain layout adds directories, but avoids an unsearchable flat
  folder as the project grows.
- The project does not introduce an ECS or scene graph yet; one object does not
  justify that complexity.
- Some 2D types remain during the 3D transition. They should be removed only
  when their lessons and tests are intentionally retired.
- The renderer deliberately remains single-threaded until measured model and
  resolution workloads justify tile scheduling or SIMD complexity.
- `SoftwareRenderer` owns reusable transformed-vertex scratch storage and is
  therefore intended for one render thread at a time.
- Textures and model loading remain future pipeline stages rather than hidden
  platform dependencies.
