#version 450
layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 viewPos;
layout(location = 0) out vec4 outColor;
layout(location = 2) in vec2 fragUV;
layout(set = 0, binding = 0) uniform sampler2D tex;


void main() {
    const vec3 lightPos = vec3(-3.0, 0.5, -3.0);  // left, slightly up, in front of the cube

    // face normal from how position changes between neighbouring pixels
    vec3 n = normalize(cross(dFdx(viewPos), dFdy(viewPos)));
    if (dot(n, viewPos) > 0.0) n = -n;           // make it face the camera

    vec3 toLight = normalize(lightPos - viewPos);
    float diffuse = max(dot(n, toLight), 0.0);

    vec3 base = texture(tex, fragUV).rgb * fragColor;
    outColor = vec4(base * (0.35 + 0.65 * diffuse), 1.0);
}