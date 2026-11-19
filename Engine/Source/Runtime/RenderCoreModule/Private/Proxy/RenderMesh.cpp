#include "../../Public/Proxy/RenderMesh.h"
#include <cstring>
#include "VulkanDynamicRHL.h"
#include "VulkanRHLModule.h"
#include "VulkanRHLCommandBuffer.h"
#include "RenderCoreCommon.h"

namespace RenderCore {
     std::array<RenderMeshChannelStaticData, RenderMeshChannelType::RMC_Count> g_renderMeshChannelData = {
          RenderMeshChannelStaticData::MakeTypedStaticData(
               VulkanRHLShaderSemanticType::Position,
               VulkanRHLFormat::FE_R32G32B32_SFloat,
               sizeof(glm::vec3),
               glm::vec3(0.0f)
               ), // RMC_Positions
          RenderMeshChannelStaticData::MakeTypedStaticData(
               VulkanRHLShaderSemanticType::TexCoord,
               VulkanRHLFormat::FE_R32G32_SFloat,
               sizeof(glm::vec2),
               glm::vec2(0.0f)
               ), // RMC_TexCoords
          RenderMeshChannelStaticData::MakeTypedStaticData(
               VulkanRHLShaderSemanticType::Color,
               VulkanRHLFormat::FE_R8G8B8A8_UNorm,
               sizeof(glm::u8vec4),
               glm::u8vec4(255)
               ), // RMC_Colors
     };

     std::array<RenderMeshChannelTypeGroup, RENDER_CORE_CHANNEL_GROUPS_COUNT> g_renderMeshChannelGroups = {
          RenderMeshChannelTypeGroup({RenderMeshChannelType::RMC_Positions}),
          RenderMeshChannelTypeGroup({RenderMeshChannelType::RMC_TexCoords}),
          RenderMeshChannelTypeGroup({RenderMeshChannelType::RMC_Colors}),
     };
}

RenderMeshChannelDefaultVertexBuffer::~RenderMeshChannelDefaultVertexBuffer() {
     delete m_vertexBuffer;
}

RenderMeshChannelDefaultVertexBuffer* RenderMeshChannelDefaultVertexBuffer::Create(const RenderMeshChannelDefaultVertexBufferCreateInfo &createInfo,
                                                                                   InOutCreateParams<Photon::Result> *inOutCreateParams) {
     RHLBufferCreateInfo bufferCreateInfo{RENDER_CORE_MAX_DEFAULT_VALUE_SIZE * RenderMeshChannelType::RMC_Count,
          RENDER_CORE_MAX_DEFAULT_VALUE_SIZE, VulkanRHLBufferUpdateFrequency::Static, VulkanRHLBufferUsage::VertexBuffer};
     InOutCreateParams<Photon::Result> bufferInOut{};
     VulkanRHLBuffer* defaultVertexBuffer = createInfo.m_dynamicRHL->CreateRHLBuffer(bufferCreateInfo, &bufferInOut);

     if (bufferInOut.m_result != Photon::Result::Success) {
          Photon::PushResult(bufferInOut.m_result, inOutCreateParams);
          return nullptr;
     }

     RenderMeshChannelDefaultVertexBuffer* instance = Photon::AllocateObject<RenderMeshChannelDefaultVertexBuffer>(inOutCreateParams);
     instance->m_vertexBuffer = defaultVertexBuffer;
     instance->FillBufferDefaultData(createInfo.m_rhlCommandBuffer);
     Photon::PushResult(Photon::Result::Success, inOutCreateParams);
     return instance;
}

RenderMeshChannelDefaultVertexBufferSlice RenderMeshChannelDefaultVertexBuffer::GetChannelDefaultVertexData(RenderMeshChannelType channel) const {
     return {m_vertexBuffer, static_cast<uint32_t>(RENDER_CORE_MAX_DEFAULT_VALUE_SIZE * channel)};
}

void RenderMeshChannelDefaultVertexBuffer::FillBufferDefaultData(VulkanRHLCommandBuffer* rhlCommandBuffer) {
     VulkanRHLBufferWriteInfo writeInfo{0, m_vertexBuffer->GetSize()};
     std::byte* bufferWriteRange = static_cast<std::byte*>(rhlCommandBuffer->BeginWriteBuffer(m_vertexBuffer, writeInfo));

     for (uint32_t channel = 0u; channel < RenderMeshChannelType::RMC_Count; channel++) {
          const RenderMeshChannelStaticData& channelData = RenderCore::g_renderMeshChannelData[channel];
          memcpy(bufferWriteRange + RENDER_CORE_MAX_DEFAULT_VALUE_SIZE * channel,
               channelData.m_defaultValue.data(), RENDER_CORE_MAX_DEFAULT_VALUE_SIZE);
     }

     rhlCommandBuffer->EndWriteBuffer(m_vertexBuffer, writeInfo);
}

void RenderMeshDescription::SetMeshIndices(std::span<const uint32_t> meshIndices) {
     m_meshIndices = std::as_bytes(meshIndices);
     m_meshIndexElementSize = sizeof(uint32_t);
}

void RenderMeshDescription::SetMeshIndices(std::span<const uint16_t> meshIndices) {
     m_meshIndices = std::as_bytes(meshIndices);
     m_meshIndexElementSize = sizeof(uint16_t);
}

bool RenderMeshDescription::HasChannel(RenderMeshChannelType channelType) const {
     assert(channelType < m_channels.size());
     return !m_channels[channelType].m_dataView.empty();
}

const RenderMeshChannel& RenderMeshDescription::GetChannel(RenderMeshChannelType channelType) const {
     return m_channels[channelType];
}

uint32_t RenderMeshDescription::GetVertexCount() const {
     return m_vertexCount;
}

std::span<const std::byte> RenderMeshDescription::GetMeshIndices() const {
     return m_meshIndices;
}

uint32_t RenderMeshDescription::GetMeshIndexElementSize() const {
     return m_meshIndexElementSize;
}

RenderMeshBuildData::RenderMeshBuildData(const RenderMeshBuildDataCreateInfo &createInfo) {
     assert(createInfo.m_meshDescription->GetVertexCount() != UINT32_MAX);
     assert(!createInfo.m_meshDescription->GetMeshIndices().empty());

     std::array<uint32_t, RenderMeshChannelType::RMC_Count * 2> channelMetaDataIndicesBuffer{};
     for (const RenderMeshChannelTypeGroup& channelGroup : RenderCore::g_renderMeshChannelGroups) {
          uint32_t channelsWithDataPtr{}, emptyChannelsPtr = RenderMeshChannelType::RMC_Count;
          uint64_t channelsWithDataAccumulatedSize{};

          for (uint32_t i = 0u; i < channelGroup.m_packedMeshChannels.size(); i++) {
               RenderMeshChannelType packedChannelType = channelGroup.m_packedMeshChannels[i];
               if (createInfo.m_meshDescription->HasChannel(packedChannelType)) {
                    channelMetaDataIndicesBuffer[channelsWithDataPtr] = i;
                    ++channelsWithDataPtr;
                    channelsWithDataAccumulatedSize += createInfo.m_meshDescription->GetChannel(packedChannelType).m_dataView.size();
               }
               else {
                    channelMetaDataIndicesBuffer[emptyChannelsPtr] = i;
                    ++emptyChannelsPtr;
               }
          }

          if (channelsWithDataAccumulatedSize != 0u) {
               RenderMeshStreamData interleavedStreamData{};
               interleavedStreamData.m_channelsAccumulatedData.resize(channelsWithDataAccumulatedSize);
               interleavedStreamData.m_hasChannelsData = true;

               interleavedStreamData.m_channels.reserve(channelsWithDataPtr);
               uint32_t streamElementStride{};
               for (uint32_t channelPtr = 0u; channelPtr < channelsWithDataPtr; channelPtr++) {
                    RenderMeshChannelType channelType = channelGroup.m_packedMeshChannels[channelMetaDataIndicesBuffer[channelPtr]];
                    interleavedStreamData.m_channels.emplace_back(channelType);
                    streamElementStride += RenderCore::g_renderMeshChannelData[channelType].m_expectedElementSize;
               }

               for (uint32_t vertexIndex = 0u; vertexIndex < createInfo.m_meshDescription->GetVertexCount(); vertexIndex++) {
                    uint32_t channelDataOffset{};
                    for (RenderMeshChannelType packedChannelType : interleavedStreamData.m_channels) {
                         const RenderMeshChannel& packedChannel = createInfo.m_meshDescription->GetChannel(packedChannelType);
                         const RenderMeshChannelStaticData& channelStaticData = RenderCore::g_renderMeshChannelData[packedChannelType];
                         std::memcpy(
                              interleavedStreamData.m_channelsAccumulatedData.data() + vertexIndex * streamElementStride + channelDataOffset,
                              packedChannel.m_dataView.data() + vertexIndex * channelStaticData.m_expectedElementSize,
                              channelStaticData.m_expectedElementSize
                              );

                         channelDataOffset += channelStaticData.m_expectedElementSize;
                    }
               }

               interleavedStreamData.m_channelsAccumulatedElementSize = streamElementStride;
               m_meshStreams.emplace_back(std::move(interleavedStreamData));
          }

          for (uint32_t emptyChannelPtr = RenderMeshChannelType::RMC_Count; emptyChannelPtr < emptyChannelsPtr; emptyChannelPtr++) {
               RenderMeshChannelType emptyChannelType = channelGroup.m_packedMeshChannels[channelMetaDataIndicesBuffer[emptyChannelPtr]];
               m_meshStreams.emplace_back(std::vector{emptyChannelType}, std::vector<std::byte>{}, 0u, false);
          }
     }

     std::span<const std::byte> meshIndices = createInfo.m_meshDescription->GetMeshIndices();
     m_meshIndices.m_data.assign(meshIndices.begin(), meshIndices.end());
     m_meshIndices.m_elementSize = createInfo.m_meshDescription->GetMeshIndexElementSize();
}

const std::vector<RenderMeshStreamData> & RenderMeshBuildData::GetMeshStreams() const {
     return m_meshStreams;
}

const RenderMeshIndexData& RenderMeshBuildData::GetMeshIndices() const {
     return m_meshIndices;
}

RenderMesh::~RenderMesh() {
     delete m_vertexInput;
     for (VulkanRHLBuffer* vertexBuffer : m_vertexBuffers)
          delete vertexBuffer;

     delete m_indexBuffer;
}

RenderMesh* RenderMesh::Create(const RenderMeshCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
     VulkanRHLModule* vulkanRHLModule = GET_VULKAN_RHL_MODULE();
     VulkanDynamicRHL* dynamicRHL = vulkanRHLModule->GetVulkanDynamicRHL();
     VulkanRHLCommandBufferImmediate* rhlCommandBuffer = vulkanRHLModule->GetCommandBufferImmediate();

     VulkanRHLVertexLayoutDescriptor vertexLayoutDescriptor{};
     std::vector<VulkanRHLBuffer*> vertexBuffers{};
     std::vector<VulkanRHLVertexStream> meshVertexStreams{};
     meshVertexStreams.reserve(RenderMeshChannelType::RMC_Count);
     vertexBuffers.reserve(RenderMeshChannelType::RMC_Count);

     uint32_t streamSource{};
     for (uint32_t i = 0u; i < createInfo.m_meshBuildData->GetMeshStreams().size(); i++) {
          const RenderMeshStreamData& meshStream = createInfo.m_meshBuildData->GetMeshStreams()[i];
          if (meshStream.m_hasChannelsData) {
               RHLBufferCreateInfo vertexBufferCreateInfo{meshStream.m_channelsAccumulatedData.size(),meshStream.m_channelsAccumulatedElementSize,
                    VulkanRHLBufferUpdateFrequency::Static, VulkanRHLBufferUsage::VertexBuffer};
               InOutCreateParams<Photon::Result> vertexBufferInOut{};
               VulkanRHLBuffer* vertexBuffer = dynamicRHL->CreateRHLBuffer(vertexBufferCreateInfo, &vertexBufferInOut);
               if (vertexBufferInOut.m_result != Photon::Result::Success) {
                    Photon::PushResult(vertexBufferInOut.m_result, inOutCreateParams);
                    return nullptr;
               }

               VulkanRHLBufferWriteInfo writeInfo{0, vertexBuffer->GetSize()};
               void* writeRange = rhlCommandBuffer->BeginWriteBuffer(vertexBuffer, writeInfo);
               std::memcpy(writeRange, meshStream.m_channelsAccumulatedData.data(), meshStream.m_channelsAccumulatedData.size());
               rhlCommandBuffer->EndWriteBuffer(vertexBuffer, writeInfo);
               vertexLayoutDescriptor.AddStreamDescription({streamSource,
                    meshStream.m_channelsAccumulatedElementSize, VulkanRHLVertexInputRate::PerVertex});
               vertexBuffers.emplace_back(vertexBuffer);
               meshVertexStreams.emplace_back(streamSource, vertexBuffer, 0);

               uint32_t vertexAttributeOffset{};
               for (RenderMeshChannelType channelType : meshStream.m_channels)
                    AddVertexAttributeDescription(vertexLayoutDescriptor, channelType, streamSource, vertexAttributeOffset);

               ++streamSource;
          }
          else {
               uint32_t vertexAttributeOffset{};
               for (RenderMeshChannelType emptyChannelType : meshStream.m_channels) {
                    vertexLayoutDescriptor.AddStreamDescription({streamSource,
                         0, VulkanRHLVertexInputRate::PerVertex});

                    AddVertexAttributeDescription(vertexLayoutDescriptor, emptyChannelType, streamSource, vertexAttributeOffset);

                    const RenderMeshChannelDefaultVertexBufferSlice& defaultVertexBufferSlice =
                         RenderCore::g_renderMeshDefaultVertexBuffer->GetChannelDefaultVertexData(emptyChannelType);

                    meshVertexStreams.emplace_back(streamSource, defaultVertexBufferSlice.m_vertexBuffer, defaultVertexBufferSlice.m_offset);
                    ++streamSource;
               }
          }
     }

     const RenderMeshIndexData& meshIndices = createInfo.m_meshBuildData->GetMeshIndices();
     RHLBufferCreateInfo indexBufferCreateInfo{meshIndices.m_data.size(),meshIndices.m_elementSize,
          VulkanRHLBufferUpdateFrequency::Static, VulkanRHLBufferUsage::IndexBuffer};
     InOutCreateParams<Photon::Result> indexBufferInOut{};
     VulkanRHLBuffer* indexBuffer = dynamicRHL->CreateRHLBuffer(indexBufferCreateInfo, &indexBufferInOut);
     if (indexBufferInOut.m_result != Photon::Result::Success) {
          Photon::PushResult(indexBufferInOut.m_result, inOutCreateParams);
          return nullptr;
     }

     VulkanRHLBufferWriteInfo indexWriteInfo{0, indexBuffer->GetSize()};
     void* indexWriteRange = rhlCommandBuffer->BeginWriteBuffer(indexBuffer, indexWriteInfo);
     memcpy(indexWriteRange, meshIndices.m_data.data(), meshIndices.m_data.size());
     rhlCommandBuffer->EndWriteBuffer(indexBuffer, indexWriteInfo);

     VulkanRHLVertexInput* vertexInput = dynamicRHL->CreateVertexInput({vertexLayoutDescriptor, std::move(meshVertexStreams)});

     RenderMesh* instance = Photon::AllocateObject<RenderMesh>(inOutCreateParams);
     instance->m_vertexBuffers = std::move(vertexBuffers);
     instance->m_vertexInput = vertexInput;
     instance->m_indexBuffer = indexBuffer;
     instance->m_indexCount = meshIndices.m_data.size() / meshIndices.m_elementSize;
     Photon::PushResult(Photon::Result::Success, inOutCreateParams);
     return instance;
}

void RenderMesh::AddVertexAttributeDescription(VulkanRHLVertexLayoutDescriptor &vertexLayoutDescriptor,
     RenderMeshChannelType channelType, uint32_t streamSource, uint32_t &vertexAttributeOffset) {
     const RenderMeshChannelStaticData& channelStaticData = RenderCore::g_renderMeshChannelData[channelType];
     vertexLayoutDescriptor.AddVertexDescription({
          VulkanRHLShaderSemantic(channelStaticData.m_shaderSemanticType, 0),
          channelStaticData.m_rhlFormat,
          streamSource,
          vertexAttributeOffset
     });

     vertexAttributeOffset += channelStaticData.m_expectedElementSize;
}
