#include "Interop/Common.h"
#include "Interop/Fxaa.h"
#include "root_signature.hlsli"

#define FXAA_PC 1
#define FXAA_HLSL_5 1
#define FXAA_QUALITY__PRESET 12
#include "ThirdParty/Fxaa3_11.h"

ConstantBuffer<FxaaConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);

[shader("compute")]
[RootSignature(ROOT_SIGNATURE)]
[numthreads(8, 8, 1)]
void FxaaCS(uint3 dispatchThreadId : SV_DispatchThreadID) {
    const uint2 pixelCoords = dispatchThreadId.xy;
    if (any(pixelCoords >= sceneInfoCB.screenResolution))
        return;

    Texture2D<float4> inputTexture = ResourceDescriptorHeap[constantsCB.InputIndex];
    RWTexture2D<float4> outputTexture = ResourceDescriptorHeap[constantsCB.OutputIndex];

    const float2 rcpFrame = 1.0f / float2(sceneInfoCB.screenResolution);
    const float2 uv = (float2(pixelCoords) + 0.5f) * rcpFrame;

    FxaaTex tex = {linearClampSampler, inputTexture};

    // Arguments not listed by name are console-only and ignored on PC.
    const float4 color = FxaaPixelShader(uv, 0.0f, tex, tex, tex, rcpFrame, 0.0f, 0.0f, 0.0f,
                                         constantsCB.Subpix, constantsCB.EdgeThreshold, constantsCB.EdgeThresholdMin,
                                         0.0f, 0.0f, 0.0f, 0.0f);

    outputTexture[pixelCoords] = float4(color.rgb, 1.0f);
}
