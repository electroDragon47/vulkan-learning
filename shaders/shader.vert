#version 450
layout(push_constant) uniform Push { float angle; float aspect; } push;
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inColor;
layout(location = 0) out vec3 fragColor;

void main() {
    float a = push.angle, b = push.angle * 0.7;
    float ca = cos(a), sa = sin(a), cb = cos(b), sb = sin(b);

    // rotate around Y, then X
    vec3 p = vec3(ca * inPos.x + sa * inPos.z, inPos.y, -sa * inPos.x + ca * inPos.z);
    p = vec3(p.x, cb * p.y - sb * p.z, sb * p.y + cb * p.z);
    p.z += 3.0;  // push it in front of the camera (+Z forward, like your voxel engine)

    float f = 1.732, n = 0.1, fr = 100.0;  // f ≈ 60° vertical FOV
    // -y because Vulkan's Y points down; w = p.z gives perspective
    gl_Position = vec4(p.x * f / push.aspect, -p.y * f, (p.z - n) * fr / (fr - n), p.z);
    fragColor = inColor;
}