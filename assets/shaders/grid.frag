
#version 450

layout(location = 0) in vec2 ndcPosition;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform GridCameraData {
    mat4 inverseViewProjection;
    mat4 viewProjection;
    vec4 cameraPosition;
} camera;

const float MINOR_GRID_SIZE = 1.0;
const float MAJOR_GRID_SIZE = 10.0;

const vec3 GRID_COLOR = vec3(0.35, 0.38, 0.42);
const vec3 X_AXIS_COLOR = vec3(0.85, 0.22, 0.22);
const vec3 Z_AXIS_COLOR = vec3(0.25, 0.48, 0.95);

float gridLine(vec2 coordinate, float spacing) {
    vec2 coord = coordinate / spacing;

    vec2 derivative = max(fwidth(coord), vec2(0.0001));

    vec2 distanceToLine =
        abs(fract(coord - 0.5) - 0.5) / derivative;

    return 1.0 - min(
            min(distanceToLine.x, distanceToLine.y),
            1.0
        );
}

void main() {
    // Reconstruct two points along the camera ray.
    // Vulkan's clip-space depth range is [0, 1].

    vec4 nearPoint =
        camera.inverseViewProjection *
            vec4(ndcPosition, 0.0, 1.0);

    vec4 farPoint =
        camera.inverseViewProjection *
            vec4(ndcPosition, 1.0, 1.0);

    nearPoint /= nearPoint.w;
    farPoint /= farPoint.w;

    vec3 rayOrigin = nearPoint.xyz;
    vec3 rayDirection = normalize(farPoint.xyz - rayOrigin);

    // Intersect the ray with the world XZ plane (Y = 0).

    if (abs(rayDirection.y) < 0.0001) {
        discard;
    }

    float t = -rayOrigin.y / rayDirection.y;

    if (t < 0.0) {
        discard;
    }

    vec3 worldPosition = rayOrigin + t * rayDirection;

    // Project the intersection back into Vulkan clip space.
    // This gives the grid its actual scene depth.

    vec4 clipPosition =
        camera.viewProjection * vec4(worldPosition, 1.0);

    float depth = clipPosition.z / clipPosition.w;

    if (depth < 0.0 || depth > 1.0) {
        discard;
    }

    gl_FragDepth = depth;

    vec2 coordinates = worldPosition.xz;

    // Minor and major grid lines.

    float minorGrid = gridLine(coordinates, MINOR_GRID_SIZE);
    float majorGrid = gridLine(coordinates, MAJOR_GRID_SIZE);

    // Distance-based fading.

    float distanceFromCamera =
        distance(worldPosition.xz, camera.cameraPosition.xz);

    float fade = 1.0 - smoothstep(40.0, 120.0, distanceFromCamera);

    // Base grid appearance.

    vec3 color = GRID_COLOR;

    float alpha = minorGrid * 0.25;
    alpha = max(alpha, majorGrid * 0.55);

    // X axis (red).
    float xAxis =
        1.0 - smoothstep(0.0, fwidth(worldPosition.z) * 1.5,
                abs(worldPosition.z));

    // Z axis (blue).
    float zAxis =
        1.0 - smoothstep(0.0, fwidth(worldPosition.x) * 1.5,
                abs(worldPosition.x));

    if (xAxis > 0.0) {
        color = mix(color, X_AXIS_COLOR, xAxis);
        alpha = max(alpha, xAxis);
    }

    if (zAxis > 0.0) {
        color = mix(color, Z_AXIS_COLOR, zAxis);
        alpha = max(alpha, zAxis);
    }

    alpha *= fade;

    if (alpha < 0.02) {
        discard;
    }

    outColor = vec4(color, alpha);
}
