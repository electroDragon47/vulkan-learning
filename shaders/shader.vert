#version 450
layout(push_constant) uniform Push { float angle; float aspect; } push;
layout(location = 0) out vec3 fragColor;
layout(location = 0) in vec2 inPos;
layout(location = 1) in vec3 inColor;

void main() {
    float c = cos(push.angle), s = sin(push.angle);
    vec2 p = mat2(c, s, -s, c) * inPos;
    p.x /= push.aspect;
    gl_Position = vec4(p, 0.0, 1.0);
    fragColor = inColor;
}