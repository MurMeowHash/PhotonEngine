#pragma once

struct ViewUniformData {
    float4x4 WorldToView;
    float4x4 ViewToClip;
    float4x4 WorldToClip;
    float Time;
};

ConstantBuffer<ViewUniformData> View;