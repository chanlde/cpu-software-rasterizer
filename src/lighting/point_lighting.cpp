#include "cg/lighting/point_lighting.h"

#include <algorithm>
#include <cmath>

namespace {

Vec3 multiplyRgb(Vec3 left, Vec3 right) {
    return {
        left.x * right.x,
        left.y * right.y,
        left.z * right.z
    };
}

} // namespace

Vec3 evaluatePointLightDiffuse(
    Vec3 surfacePosition,
    Vec3 surfaceNormal,
    const PointLight& light,
    float minimumLightDistance
) {
    // Lambert diffuse uses the direction from the shaded point to the light.
    const Vec3 surfaceToLight = light.position - surfacePosition;
    const float distanceSquared = surfaceToLight.lengthSquared();
    if (distanceSquared == 0.0f || surfaceNormal.lengthSquared() == 0.0f) {
        return {};
    }

    const Vec3 directionToLight = surfaceToLight.normalized();
    const Vec3 normal = surfaceNormal.normalized();

    // Lambert's cosine law: a surface receives no direct light when the
    // light lies behind it, and receives the maximum when N and L align.
    const float diffuse = std::max(0.0f, normal.dot(directionToLight));

    // Ideal point-light falloff follows the inverse-square law. The minimum
    // distance is only a numerical/artist control near the singularity r=0.
    const float safeMinimumDistance = std::max(0.001f, minimumLightDistance);
    const float attenuation = std::max(0.0f, light.intensity)
        / std::max(
            distanceSquared,
            safeMinimumDistance * safeMinimumDistance
        );
    const float brightness = diffuse * attenuation;

    return light.color * brightness;
}

Vec4 shadePointLightDiffuse(
    Vec4 albedo,
    Vec3 surfacePosition,
    Vec3 surfaceNormal,
    const PointLight& light,
    float minimumLightDistance
) {
    const Vec3 diffuse = evaluatePointLightDiffuse(
        surfacePosition,
        surfaceNormal,
        light,
        minimumLightDistance
    );
    return {
        albedo.x * diffuse.x,
        albedo.y * diffuse.y,
        albedo.z * diffuse.z,
        albedo.w
    };
}

Vec4 shadePointLight(
    Vec4 albedo,
    Vec3 surfacePosition,
    Vec3 surfaceNormal,
    const LightingContext& lighting
) {
    const LightingParameters& parameters = lighting.parameters;

    // Step 1: normalize the interpolated world-space normal. Interpolation
    // changes its length, so using it directly would change light intensity.
    const Vec3 normal = surfaceNormal.normalized();
    if (normal.lengthSquared() == 0.0f) {
        return albedo;
    }

    // Step 2: ambient term.
    // This is a cheap constant approximation of indirect/environment light;
    // it keeps surfaces that receive no direct light from becoming pure black.
    const Vec3 albedoRgb{albedo.x, albedo.y, albedo.z};
    const Vec3 ambient = multiplyRgb(
        albedoRgb,
        parameters.ambientColor
            * std::max(0.0f, parameters.ambientStrength)
    );

    // Step 3: Lambert diffuse term with point-light inverse-square falloff.
    // Diffuse light is multiplied by albedo because the material absorbs some
    // wavelengths and reflects the remaining body color.
    const Vec3 diffuseFactor = evaluatePointLightDiffuse(
        surfacePosition,
        normal,
        lighting.pointLight,
        parameters.minimumLightDistance
    );
    const Vec3 diffuse = multiplyRgb(albedoRgb, diffuseFactor);

    // Step 4: Blinn-Phong specular term.
    // L points to the light, V points to the camera, and H is their halfway
    // direction. A normal close to H produces a view-dependent highlight.
    Vec3 specular;
    const Vec3 surfaceToLight =
        lighting.pointLight.position - surfacePosition;
    const Vec3 surfaceToCamera = lighting.cameraPosition - surfacePosition;
    if (normal.dot(surfaceToLight) > 0.0f
        && surfaceToLight.lengthSquared() > 0.0f
        && surfaceToCamera.lengthSquared() > 0.0f) {
        const Vec3 lightDirection = surfaceToLight.normalized();
        const Vec3 viewDirection = surfaceToCamera.normalized();
        const Vec3 halfway = (lightDirection + viewDirection).normalized();

        // The direct specular contribution uses the same point-light distance
        // falloff as the direct diffuse contribution.
        const float safeMinimumDistance = std::max(
            0.001f,
            parameters.minimumLightDistance
        );
        const float attenuation = std::max(
            0.0f,
            lighting.pointLight.intensity
        ) / std::max(
            surfaceToLight.lengthSquared(),
            safeMinimumDistance * safeMinimumDistance
        );

        // Blinn-Phong: increasing shininess makes the highlight smaller and
        // sharper. Unlike diffuse, this simplified highlight is not tinted by
        // the base albedo; it is tinted by the light color.
        const float specularPower = std::pow(
            std::max(0.0f, normal.dot(halfway)),
            std::max(1.0f, parameters.shininess)
        );
        specular = lighting.pointLight.color
            * (std::max(0.0f, parameters.specularStrength)
                * specularPower
                * attenuation);
    }

    // Step 5: combine the three RGB terms and preserve material alpha.
    // The framebuffer conversion later clamps channels to the display range.
    return {
        ambient.x + diffuse.x + specular.x,
        ambient.y + diffuse.y + specular.y,
        ambient.z + diffuse.z + specular.z,
        albedo.w
    };
}
