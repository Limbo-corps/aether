#version 450

// Receive the interpolated color from the vertex shader.
layout(location = 0) in vec3 fragColor;

// Final color written to the framebuffer.
layout(location = 0) out vec4 outColor;

void main()
{
    // Use the interpolated RGB color.
    // Alpha is set to 1.0 (fully opaque).
    outColor = vec4(fragColor, 1.0);
}
