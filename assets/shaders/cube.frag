
#version 450

// Interpolated color received from the vertex shader.
layout(location = 0) in vec3 fragmentColor;

// Final pixel color written to the scene color attachment.
layout(location = 0) out vec4 outColor;

void main() {
    outColor = vec4(fragmentColor, 1.0);
}
