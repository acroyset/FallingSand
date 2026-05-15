#version 410 core

uniform usampler2D maskTex;
uniform ivec2 resolution;

uniform ivec2 mousePos;
uniform int mouseDown;
uniform int eraseDown;
uniform int wallDown;
uniform int brushRadius;
uniform int frame;

layout(location = 0) out uint outMask;

bool inside(ivec2 p)
{
    return p.x >= 0 && p.x < resolution.x && p.y < resolution.y;
}

uint getCell(ivec2 p)
{
    if (!inside(p)) {
        return 2u;
    }

    return texelFetch(maskTex, p, 0).r;
}

bool empty(ivec2 p)
{
    return inside(p) && getCell(p) == 0u;
}

void main()
{
    ivec2 p = ivec2(gl_FragCoord.xy);

    uint current = getCell(p);
    uint result = current;

    int phase = frame % 7;

    // phase 0: straight down
    if (phase == 0) {
        if (current == 1u && empty(p + ivec2(0, -1))) {
            result = 0u;
        }

        if (current == 0u && getCell(p + ivec2(0, 1)) == 1u) {
            if (empty(p)) {
                result = 1u;
            }
        }
    }

    // phase 1: down-left
    if (phase == 1 || phase == 3 || phase == 5) {
        ivec2 target = p + ivec2(-1, -1);
        ivec2 source = p + ivec2(1, 1);

        if (current == 1u &&
        !empty(p + ivec2(0, -1)) &&
        empty(target)) {
            result = 0u;
        }

        if (current == 0u &&
        getCell(source) == 1u &&
        !empty(source + ivec2(0, -1))) {
            result = 1u;
        }
    }

    // phase 2: down-right
    if (phase == 2 || phase == 4 || phase == 6) {
        ivec2 target = p + ivec2(1, -1);
        ivec2 source = p + ivec2(-1, 1);

        if (current == 1u &&
        !empty(p + ivec2(0, -1)) &&
        empty(target)) {
            result = 0u;
        }

        if (current == 0u &&
        getCell(source) == 1u &&
        !empty(source + ivec2(0, -1))) {
            result = 1u;
        }
    }

    // mouse brush
    ivec2 d = p - mousePos;
    bool inBrush = dot(d, d) <= brushRadius * brushRadius;

    // sand does not overwrite walls
    if (inBrush && mouseDown == 1 && current != 2u) {
        result = 1u;
    }

    // wall overwrites sand
    if (inBrush && wallDown == 1) {
        result = 2u;
    }

    // erase overwrites everything
    if (inBrush && eraseDown == 1) {
        result = 0u;
    }

    outMask = result;
}