#pragma once

struct ObjectUniformData {
    float4x4 localToWorld;
};

ConstantBuffer<ObjectUniformData> Object;