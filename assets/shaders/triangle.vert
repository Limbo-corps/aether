
#version 450

// Vertex attributes supplied by the vertex buffer.
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;

// Color passed to the fragment shader.
layout(location = 0) out vec3 fragColor;

// Uniform buffer supplied through descriptor set 0, binding 0.
layout(set = 0, binding = 0, std140) uniform UniformBufferObject
{
    mat4 model;
    mat4 view;
    mat4 projection;
} ubo;

void main()
{
    // Transform the vertex from local space to clip space.
    gl_Position =
        ubo.projection *
            ubo.view *
            ubo.model *
            vec4(inPosition, 1.0);

    fragColor = inColor;
}
