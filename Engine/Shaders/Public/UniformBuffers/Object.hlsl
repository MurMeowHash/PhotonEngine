#pragma once

struct ObjectUniformData {
    float4x4 LocalToWorld;
};

ConstantBuffer<ObjectUniformData> Object;