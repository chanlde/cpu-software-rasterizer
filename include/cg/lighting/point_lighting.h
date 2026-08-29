#pragma once

#include "cg/lighting/point_light.h"
#include "cg/math/vec4.h"

/**
 * Tunable terms used by the teaching renderer's Blinn-Phong model.
 *
 * Final RGB = ambient + Lambert diffuse + Blinn-Phong specular.
 */
struct LightingParameters {
    // Constant approximation of indirect light arriving from the environment.
    Vec3 ambientColor{1.0f, 1.0f, 1.0f};
    float ambientStrength = 0.12f;

    // Blinn-Phong material controls. Larger shininess narrows the highlight.
    float specularStrength = 0.35f;
    float shininess = 32.0f;

    // Prevents the inverse-square point light from exploding near distance 0.
    float minimumLightDistance = 0.25f;
};

/** Per-draw lighting state required for world-space fragment shading. */
struct LightingContext {
    PointLight pointLight;
    Vec3 cameraPosition;
    LightingParameters parameters;
};

/**
 * Evaluates the RGB Lambert diffuse factor from one point light.
 *
 * surfacePosition and surfaceNormal must use the same coordinate space as the
 * light position.
 */
Vec3 evaluatePointLightDiffuse(
    Vec3 surfacePosition,
    Vec3 surfaceNormal,
    const PointLight& light,
    float minimumLightDistance = 0.25f
);

/** Applies a point-light diffuse factor while preserving albedo alpha. */
Vec4 shadePointLightDiffuse(
    Vec4 albedo,
    Vec3 surfacePosition,
    Vec3 surfaceNormal,
    const PointLight& light,
    float minimumLightDistance = 0.25f
);

/**
 * Shades one world-space surface point with a simplified Blinn-Phong model.
 *
 * Components:
 * 1. ambient  = albedo * ambientColor * ambientStrength
 * 2. diffuse  = albedo * lightColor * max(dot(N, L), 0) * intensity / r^2
 * 3. specular = lightColor * max(dot(N, H), 0)^shininess
 *               * specularStrength * intensity / r^2
 *
 * H is normalize(L + V), so this is Blinn-Phong rather than the original
 * Phong model, which reflects -L around N and compares that vector with V.
 */
Vec4 shadePointLight(
    Vec4 albedo,
    Vec3 surfacePosition,
    Vec3 surfaceNormal,
    const LightingContext& lighting
);
