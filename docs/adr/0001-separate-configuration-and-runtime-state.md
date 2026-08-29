# ADR-0001: Separate Configuration and Runtime State

## Status

Accepted

## Context

`Application` previously stored window dimensions, polygon data, pivot, angle,
zoom, camera offset, renderer options, platform objects, and UI objects as a
flat list. Constants such as zoom limits were also embedded in input-handling
code. This made ownership unclear for a learner and made future controls harder
to add safely.

## Decision

- Centralize defaults and tuning values in `AppSettings`.
- Store camera state and cursor-centered zoom behavior in `Camera2D`.
- Store polygon geometry and its model transform in `PolygonObject2D`.
- Keep `Application` as the coordinator of input, update, and render phases.
- Keep the existing CPU renderer and SDL boundary unchanged.
- Keep editor controls in a Dear ImGui overlay outside the CPU rasterizer.

## Alternatives Considered

- Keep all fields in `Application`: fewer files, but unclear ownership and more
  magic numbers as features grow.
- Build an entity-component system: flexible for a large scene, but excessive
  for a teaching program that currently renders one polygon.
- Introduce a full scene graph: useful for parent-child transforms, but adds a
  concept that the current feature set does not need.

## Consequences

Positive:

- Parameters have one discoverable location.
- Current object and camera values are grouped by ownership.
- Camera behavior can be tested without constructing an SDL window.
- `Application` shows the frame pipeline more clearly.

Negative:

- Two small types and one source file are added.
- Some settings are runtime-adjustable while others are effectively fixed;
  this distinction may warrant separate types if configuration grows.

## Trade-off

The design favors learning clarity and testable ownership over the absolute
minimum file count, while deliberately avoiding a scene graph or ECS until a
real requirement justifies either one.
