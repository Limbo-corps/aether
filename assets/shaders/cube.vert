
#version 450

// Vertex position: location 0 matches Vertex::x, y, z.
layout(location = 0) in vec3 inPosition;

// Vertex color: location 1 matches Vertex::r, g, b.
layout(location = 1) in vec3 inColor;

// Camera and model transformation data.
layout(set = 0, binding = 0) uniform CameraData {
    mat4 viewProjection;
    mat4 model;
} camera;

// Pass the vertex color to the fragment shader.
layout(location = 0) out vec3 fragmentColor;

void main() {
    gl_Position =
        camera.viewProjection *
            camera.model *
            vec4(inPosition, 1.0);

    fragmentColor = inColor;
}
