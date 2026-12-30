#include "Interop/Common.h"
#include "Interop/Blur.h"
#include "Interop/BlurKernel.h"
#include "root_signature.hlsli"

ConstantBuffer<BlurConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);
ConstantBuffer<BlurWeights> blurWeightsCB : register(b2);

[shader("compute")]
[RootSignature(ROOT_SIGNATURE)]
[numthreads(8, 8, 1)]
void BlurCS(uint3 dispatchThreadId : SV_DispatchThreadID) {
    const uint2 pixelCoords = dispatchThreadId.xy;

    Texture2D<float> inputTexture = ResourceDescriptorHeap[constantsCB.InputIndex];
    RWTexture2D<float> outputTexture = ResourceDescriptorHeap[constantsCB.OutputIndex];

    uint width, height;
    outputTexture.GetDimensions(width, height);
    if (any(pixelCoords >= uint2(width, height)))
        return;

    const int2 axis = constantsCB.Horizontal != 0 ? int2(1, 0) : int2(0, 1);
    const int2 maximum = int2(width, height) - 1;

    float blurred = 0.0f;
    for (int offset = -int(constantsCB.Radius); offset <= int(constantsCB.Radius); ++offset) {
        const int2 samplePixel = clamp(int2(pixelCoords) + axis * offset, int2(0, 0), maximum);
        const uint weightIndex = abs(offset);
        const float weight = blurWeightsCB.Weights[weightIndex / 4][weightIndex % 4];
        blurred += inputTexture[uint2(samplePixel)] * weight;
    }

    outputTexture[pixelCoords] = blurred;
}
