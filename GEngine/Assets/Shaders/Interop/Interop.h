#ifndef SHADER_INTEROP_H
#define SHADER_INTEROP_H

#ifdef __cplusplus

#include <DirectXMath.h>

#include <cstdint>

using float3x3 = DirectX::XMFLOAT3X3;
using float3x4 = DirectX::XMFLOAT3X4;
using float4x4 = DirectX::XMFLOAT4X4;
using float2 = DirectX::XMFLOAT2;
using float3 = DirectX::XMFLOAT3;
using float4 = DirectX::XMFLOAT4;
using uint2 = DirectX::XMUINT2;
using uint3 = DirectX::XMUINT3;
using uint4 = DirectX::XMUINT4;
using int2 = DirectX::XMINT2;
using int3 = DirectX::XMINT3;
using int4 = DirectX::XMINT4;

#define row_major
#define INTEROP_CONSTANT inline constexpr

#else

#define INTEROP_CONSTANT static const

#endif // __cplusplus

INTEROP_CONSTANT float kHalfMax = 65504.0f;

#endif // SHADER_INTEROP_H
