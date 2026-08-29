# ADR-0002: Use Dear ImGui for Editor Controls

## Status

Accepted

## Context

The original bitmap menu supported three buttons in the upper-left corner.
Future graphics work will add numeric transforms, camera tuning, rasterizer
modes, debug overlays, and performance information. Extending the custom menu
would require building text input, sliders, scrolling, focus, clipping, and
control-state behavior unrelated to the rasterization learning goals.

## Decision

- Use Dear ImGui v1.92.9 through CMake FetchContent.
- Use the official SDL2 platform and SDL_Renderer2 backends.
- Present a fixed, scrollable Inspector on the right side of the window.
- Render Dear ImGui after the CPU framebuffer and before `SDL_RenderPresent`.
- Forward SDL events through a generic input callback and respect Dear ImGui's
  mouse and keyboard capture flags.

## Alternatives Considered

- Continue the custom bitmap UI: no dependency, but rapidly increasing widget
  and interaction work.
- Use a retained desktop toolkit such as Qt: extensive widgets, but a much
  larger application and build-system change.
- Open a separate configuration window: preserves the viewport, but makes
  graphics experiments harder to scan and adjust.

## Consequences

Positive:

- New parameters can be added with compact C++ calls.
- Numeric editing, scrolling, focus, and keyboard navigation are available.
- UI rendering remains separate from the educational CPU rasterizer.

Negative:

- The first CMake configure requires GitHub access.
- The project gains a third-party C++ dependency and additional build time.
- SDL event and frame presentation lifecycles now include an editor overlay.

## Trade-off

The dependency cost is accepted to keep development focused on graphics
algorithms rather than rebuilding a general-purpose widget toolkit.
