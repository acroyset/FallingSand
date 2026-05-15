#version 410 core

uniform usampler2D maskTex;

out vec4 FragColor;

float hash(vec2 p)
{
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void main()
{
    ivec2 ip = ivec2(gl_FragCoord.xy);
    vec2 p = vec2(ip);

    uint v = texelFetch(maskTex, ip, 0).r;

    if (v == 1u) {
        float r = hash(p);
        vec3 base = vec3(0.95, 0.72, 0.28);
        vec3 variation = vec3(r * 0.24, r * 0.16, r * 0.06);

        FragColor = vec4(base + variation, 1.0);
    }
    else if (v == 2u) {
        FragColor = vec4(0.35, 0.35, 0.38, 1.0);
    }
    else {
        FragColor = vec4(0.02, 0.02, 0.025, 1.0);
    }
}