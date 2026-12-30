#ifndef SHADER_CUBEMAP_H
#define SHADER_CUBEMAP_H

float3 CubeFaceDirection(uint face, float2 uv) {
    const float u = uv.x * 2.0f - 1.0f;
    const float v = uv.y * 2.0f - 1.0f;

    float3 direction;
    switch (face) {
    case 0:  direction = float3(1.0f, -v, -u);  break; // +X
    case 1:  direction = float3(-1.0f, -v, u);  break; // -X
    case 2:  direction = float3(u, 1.0f, v);    break; // +Y
    case 3:  direction = float3(u, -1.0f, -v);  break; // -Y
    case 4:  direction = float3(u, -v, 1.0f);   break; // +Z
    default: direction = float3(-u, -v, -1.0f); break; // -Z
    }
    return normalize(direction);
}

#endif // SHADER_CUBEMAP_H
