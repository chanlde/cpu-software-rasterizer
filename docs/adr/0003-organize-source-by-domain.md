# ADR-0003: Organize Source by Domain

## Status

Accepted

## Context

All project headers previously lived directly under `include/`, and all source
files lived directly under `src/`. As the renderer gained 3D math, scene data,
platform code and editor code, the flat layout stopped communicating ownership.
Names also mixed forms such as `camera3d` and `scene_object3d`.

## Decision

- Group files into `app`, `config`, `geometry`, `math`, `platform`,
  `rendering`, `scene` and `ui` modules.
- Mirror public header modules under `src` where an implementation exists.
- Use `snake_case` filenames and separated dimensional suffixes, while keeping
  conventional graphics terms `vec2`, `vec3`, `vec4`, `mat3` and `mat4`.
- Prefix internal includes with `cg/` so their origin and full path are clear.
- Build core geometry, scene and rendering code once as `cg_engine` and link
  both the application and tests to it.

## Alternatives Considered

- Keep flat folders and rely on filename prefixes: minimal change, but scales
  poorly and still hides module boundaries.
- Create one folder per class: highly fragmented and not domain-oriented.
- Introduce namespaces, an ECS and a scene graph in the same change: stronger
  isolation, but too much conceptual churn for the current learning project.

## Consequences

Positive:

- File location communicates responsibility.
- Includes are unambiguous and searchable.
- New files have an obvious destination.
- Core source lists are no longer duplicated between test targets.

Negative:

- Existing local bookmarks and old documentation paths must be updated.
- Moving a class between domains now changes its include path.

## Trade-off

The project accepts slightly longer include paths in exchange for predictable
ownership, while postponing namespaces and larger engine abstractions until
they solve a demonstrated problem.
