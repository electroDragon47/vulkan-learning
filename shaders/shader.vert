#version 450
layout(push_constant) uniform Push { mat4 mvp; } push;
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inColor;
layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec3 viewPos;
layout(location = 2) in vec2 inUV;
layout(location = 2) out vec2 fragUV;

void main() {
    gl_Position = push.mvp * vec4(inPos, 1.0);
    fragColor = inColor;

    // undo the projection to get the position as the camera sees it
    const float f = 1.732, aspect = 4.0 / 3.0;
    viewPos = vec3(gl_Position.x * aspect / f, -gl_Position.y / f, gl_Position.w);
    fragUV = inUV;
}