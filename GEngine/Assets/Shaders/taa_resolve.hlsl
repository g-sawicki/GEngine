#include "Interop/Common.h"
#include "Interop/TAAResolve.h"
#include "math.hlsli"
#include "root_signature.hlsli"

ConstantBuffer<TAAResolveConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);

[shader("compute")]
[RootSignature(ROOT_SIGNATURE)]
[numthreads(8, 8, 1)]
void TAAResolveCS(uint3 dispatchThreadId : SV_DispatchThreadID) {
    const uint2 pixelCoords = dispatchThreadId.xy;
    if (any(pixelCoords >= sceneInfoCB.screenResolution))
        return;

    Texture2D<float3> hdrTexture = ResourceDescriptorHeap[constantsCB.InputIndex];
    Texture2D<float3> historyTexture = ResourceDescriptorHeap[constantsCB.HistoryIndex];
    Texture2D<float2> motionVectorsTexture = ResourceDescriptorHeap[constantsCB.MotionVectorsIndex];
    RWTexture2D<float4> outputTexture = ResourceDescriptorHeap[constantsCB.OutputIndex];

    const float3 hdrColor = hdrTexture[pixelCoords];
    const float2 motionVector = motionVectorsTexture[pixelCoords];
    const float2 previousUV = GetCenterBiasedUV(pixelCoords, sceneInfoCB.screenResolution) - motionVector;

    if (constantsCB.HistoryValid == 0 || any(previousUV < 0.0f) || any(previousUV > 1.0f)) {
        outputTexture[pixelCoords] = float4(hdrColor, 1.0f);
        return;
    }

    float3 minColor = hdrColor;
    float3 maxColor = hdrColor;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            int2 neighborCoords = pixelCoords + int2(x, y);
            neighborCoords = clamp(neighborCoords, 0, int2(sceneInfoCB.screenResolution) - 1);
            const float3 neighborColor = hdrTexture[neighborCoords];
            minColor = min(minColor, neighborColor);
            maxColor = max(maxColor, neighborColor);
        }
    }

    float3 historyColor = historyTexture.SampleLevel(linearClampSampler, previousUV, 0);
    historyColor = clamp(historyColor, minColor, maxColor);

    const float currentWeight = constantsCB.BlendFactor / (1.0f + Luminance(hdrColor));
    const float historyWeight = (1.0f - constantsCB.BlendFactor) / (1.0f + Luminance(historyColor));
    const float3 newColor = (hdrColor * currentWeight + historyColor * historyWeight) / (currentWeight + historyWeight);
    outputTexture[pixelCoords] = float4(newColor, 1.0f);
}
