#include "Interop/Common.h"
#include "Interop/GBuffer.h"
#include "Interop/MotionVectorsResolve.h"
#include "math.hlsli"
#include "root_signature.hlsli"

ConstantBuffer<MotionVectorsResolveConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);

[shader("compute")]
[RootSignature(ROOT_SIGNATURE)]
[numthreads(8, 8, 1)]
void MotionVectorsResolveCS(uint3 dispatchThreadId : SV_DispatchThreadID) {
    const uint2 pixelCoords = dispatchThreadId.xy;
    if (any(pixelCoords >= sceneInfoCB.screenResolution))
        return;

    RWTexture2D<float2> motionVectorsTexture = ResourceDescriptorHeap[constantsCB.MotionVectorsIndex];
    if (motionVectorsTexture[pixelCoords].x != kUnwrittenMotionVector)
        return;

    Texture2D<float> depthTexture = ResourceDescriptorHeap[constantsCB.DepthIndex];
    const float depth = depthTexture[pixelCoords];
    const float2 pixelUV = GetCenterBiasedUV(pixelCoords, sceneInfoCB.screenResolution);
    const float2 ndc = UVToNDC(pixelUV);

    const float4 world = mul(float4(ndc, depth, 1.0f), sceneInfoCB.inverseJitteredViewProjection);
    const bool isSky = depth == 1.0f;
    const float3 skyOffset = isSky ? sceneInfoCB.previousCameraPosition - sceneInfoCB.cameraPosition : 0.0f;
    const float4 previousPosition = world + float4(skyOffset * world.w, 0.0f);

    const float4 previousClip = mul(previousPosition, sceneInfoCB.previousViewProjection);
    motionVectorsTexture[pixelCoords] = ComputeMotionVector(pixelUV, sceneInfoCB.jitterNDC, previousClip);
}
