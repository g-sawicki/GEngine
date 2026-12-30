#ifndef SHADER_INSTANCE_H
#define SHADER_INSTANCE_H

#include "Interop/Common.h"

InstanceData LoadInstanceData(SceneInfo sceneInfo, uint instanceDataStart, uint instanceId) {
    StructuredBuffer<InstanceData> instanceDataSB = ResourceDescriptorHeap[sceneInfo.instanceDataIndex];
    return instanceDataSB[sceneInfo.instanceDataOffset + instanceDataStart + instanceId];
}

#endif // SHADER_INSTANCE_H
