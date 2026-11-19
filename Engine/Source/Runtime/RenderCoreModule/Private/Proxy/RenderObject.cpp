#include "../../Public/Proxy/RenderObject.h"
#include "VulkanDynamicRHL.h"

IMPLEMENT_SHADER_UNIFORM_STRUCT(ObjectUniformData, "Object")

RenderObject::~RenderObject() {
    delete m_objectUniformDataBuffer;
}

RenderObject::RenderObject(RenderObject &&other) noexcept
: RenderResource(std::move(other)), m_mesh(other.m_mesh), m_material(other.m_material), m_transform(other.m_transform),
m_objectUniformDataBuffer(other.m_objectUniformDataBuffer) {
    other.m_objectUniformDataBuffer = nullptr;
}

RenderObject& RenderObject::operator=(RenderObject &&other) noexcept {
    if (this == &other)
        return *this;

    delete m_objectUniformDataBuffer;
    RenderResource::operator=(std::move(other));
    m_mesh = other.m_mesh;
    m_material = other.m_material;
    m_transform = other.m_transform;
    m_objectUniformDataBuffer = other.m_objectUniformDataBuffer;
    other.m_objectUniformDataBuffer = nullptr;
    return *this;
}

Photon::Result RenderObject::Create(const RenderObjectInternalCreateInfo &createInfo, RenderObject &outObject) {
    outObject.m_mesh = createInfo.m_mesh;
    outObject.m_material = createInfo.m_material;
    outObject.UpdateTransform(createInfo.m_transform);
    RHLUniformBufferCreateInfo bufferCreateInfo{VulkanRHLBufferUpdateFrequency::Dynamic};
    InOutCreateParams<Photon::Result> bufferInOut{};
    outObject.m_objectUniformDataBuffer = createInfo.m_dynamicRHL->CreateRHLUniformBuffer<ObjectUniformData>(bufferCreateInfo, &bufferInOut);
    return bufferInOut.m_result;
}

void RenderObject::UpdateTransform(const RenderTransform &transform) {
    m_transform = transform;
}

void RenderObject::Commit(VulkanRHLCommandBuffer *rhlCommandBuffer) {
    RenderResource::Commit(rhlCommandBuffer);

    ObjectUniformData objectData{
        m_transform.m_localToWorldMatrix
    };

    rhlCommandBuffer->WriteUniformBuffer(m_objectUniformDataBuffer, &objectData);
}
