# ADR-0004: Store MSAA Color and Depth Per Sample

## Status

Accepted

## Context

The original anti-aliasing path computed several coverage points but blended
each triangle into one pixel color and wrote one pixel depth. This worked at a
mesh silhouette, where uncovered samples really represent the background, but
left background-colored seams between adjacent triangles.

## Decision

- Store one color and one depth value for every configured sample.
- Perform coverage and depth testing per sample.
- Shade once per primitive per pixel at the covered-sample centroid.
- Apply the top-left rule so exactly one adjacent triangle owns a sample on a
  shared edge.
- Resolve sample colors into the display framebuffer once after all geometry
  and debug axes have rendered.
- Keep a dedicated one-sample path that requires no multisample allocation.

## Consequences

Positive:

- Shared triangle edges no longer leak the background.
- Different primitives can occupy different samples of one pixel.
- Depth testing behaves consistently at silhouettes and intersections.

Negative:

- 4x and 16x modes use proportionally more color and depth memory.
- Covered samples still require independent depth tests.
- Resolve adds a full-frame pass when multisampling is enabled.

## Alternatives Considered

- Change `<` to `<=`: hides some equal-depth cases but does not give samples
  independent ownership.
- Apply a depth bias: moves the artifact and introduces ordering errors.
- Render at a larger resolution and downsample: simpler SSAA, but repeats more
  shading work and does not teach the MSAA storage model used here.
