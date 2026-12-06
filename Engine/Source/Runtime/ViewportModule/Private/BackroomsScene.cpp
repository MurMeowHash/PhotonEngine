#include "../Public/BackroomsScene.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <filesystem>
#include <span>
#include <glm/glm.hpp>
#include <stb/stb_image.h>
#include "PlatformInteractor.h"
#include "Proxy/RenderScene.h"
#include "Proxy/RenderMesh.h"
#include "Proxy/RenderMaterial.h"
#include "Proxy/RenderShaderResource.h"
#include "Shaders/UnlitShader.h"

namespace {
    constexpr float k_hallHalfExtent = 24.0f;
    constexpr float k_floorY = -0.5f;
    constexpr float k_ceilingY = 2.3f;

    constexpr float k_wallRepeatSize = 1.2f;
    constexpr glm::vec2 k_carpetRepeatSize = glm::vec2(2.0f, 2.0f);
    constexpr float k_ceilingTileSize = 0.8f;
    constexpr glm::vec2 k_ceilingRepeatSize = glm::vec2(4.0f * k_ceilingTileSize, 2.0f * k_ceilingTileSize);
    constexpr int k_lampTileStep = 4;
    constexpr int k_lampWidthInTiles = 2;

    constexpr const char* k_wallTexturePath = "wallpaper/wallpaper_color.png";
    constexpr glm::vec4 k_wallTint = glm::vec4(1.43f, 1.29f, 0.77f, 1.0f);
    constexpr glm::vec4 k_carpetTint = glm::vec4(2.32f, 3.08f, 1.68f, 1.0f);
    constexpr glm::vec4 k_ceilingTint = glm::vec4(0.66f, 0.61f, 0.30f, 1.0f);
    constexpr glm::vec4 k_lampTint = glm::vec4(1.0f, 1.0f, 0.97f, 1.0f);

    constexpr float k_cellSize = 2.4f;
    constexpr int k_cellsCount = 20;
    constexpr float k_wallThickness = 0.3f;
    constexpr float k_pillarHalfSize = 0.45f;
    constexpr float k_pitRimWidth = 0.3f;
    constexpr float k_pitDepth = 4.0f;
    constexpr int k_pitSideBandsCount = 4;
    constexpr float k_pitSideTopShade = 0.6f;
    constexpr float k_pitBottomShade = 0.25f;

    const std::vector<std::vector<glm::ivec2>> k_wallPolylines = {
        {{0, 0}, {20, 0}, {20, 20}, {0, 20}, {0, 0}},
        {{6, 9}, {6, 4}, {11, 4}, {11, 7}},
        {{13, 2}, {13, 8}, {17, 8}},
        {{3, 13}, {8, 13}, {8, 16}},
        {{12, 14}, {16, 14}, {16, 18}},
        {{15, 11}, {19, 11}},
        {{3, 2}, {3, 9}},
        {{17, 1}, {17, 5}},
        {{1, 11}, {4, 11}},
        {{9, 10}, {9, 12}},
    };

    const std::vector<glm::ivec2> k_pillarPoints = {
        {13, 11}, {5, 17}, {18, 17}, {15, 4},
    };

    constexpr glm::ivec2 k_pitFieldMinCell = glm::ivec2(9, 15);
    constexpr glm::ivec2 k_pitFieldMaxCell = glm::ivec2(15, 19);

    struct WallBox {
        float m_minX;
        float m_minZ;
        float m_maxX;
        float m_maxZ;
    };

    [[nodiscard]] glm::vec2 GridToWorld(const glm::ivec2& gridPoint) {
        return glm::vec2(gridPoint) * k_cellSize - glm::vec2(k_hallHalfExtent);
    }

    [[nodiscard]] bool IsPitCell(int cellX, int cellZ) {
        return cellX >= k_pitFieldMinCell.x && cellX < k_pitFieldMaxCell.x
            && cellZ >= k_pitFieldMinCell.y && cellZ < k_pitFieldMaxCell.y;
    }

    struct MeshBuilder {
        std::vector<glm::vec3> m_positions;
        std::vector<glm::vec2> m_uvs;
        std::vector<uint32_t> m_indices;

        void AddQuad(const std::array<glm::vec3, 4>& positions, const std::array<glm::vec2, 4>& uvs) {
            const uint32_t baseIndex = static_cast<uint32_t>(m_positions.size());
            for (uint32_t corner = 0u; corner < 4u; corner++) {
                m_positions.emplace_back(positions[corner]);
                m_uvs.emplace_back(uvs[corner]);
            }

            for (uint32_t index : {0u, 1u, 2u, 0u, 2u, 3u})
                m_indices.emplace_back(baseIndex + index);
        }

        void AddHorizontalQuad(float minX, float minZ, float maxX, float maxZ, float y, const glm::vec2& repeatSize) {
            AddQuad(
                {glm::vec3(minX, y, minZ), glm::vec3(maxX, y, minZ), glm::vec3(maxX, y, maxZ), glm::vec3(minX, y, maxZ)},
                {glm::vec2(minX, minZ) / repeatSize, glm::vec2(maxX, minZ) / repeatSize,
                 glm::vec2(maxX, maxZ) / repeatSize, glm::vec2(minX, maxZ) / repeatSize});
        }

        void AddVerticalFace(const glm::vec2& from, const glm::vec2& to, float topY, float bottomY, float repeatSize) {
            const bool alongX = from.x != to.x;
            const float fromU = (alongX ? from.x : from.y) / repeatSize;
            const float toU = (alongX ? to.x : to.y) / repeatSize;
            const float bottomV = (topY - bottomY) / repeatSize;

            AddQuad(
                {glm::vec3(from.x, topY, from.y), glm::vec3(to.x, topY, to.y),
                 glm::vec3(to.x, bottomY, to.y), glm::vec3(from.x, bottomY, from.y)},
                {glm::vec2(fromU, 0.0f), glm::vec2(toU, 0.0f), glm::vec2(toU, bottomV), glm::vec2(fromU, bottomV)});
        }

        void AddWallBox(const WallBox& box, float repeatSize) {
            const glm::vec2 corner00(box.m_minX, box.m_minZ);
            const glm::vec2 corner10(box.m_maxX, box.m_minZ);
            const glm::vec2 corner11(box.m_maxX, box.m_maxZ);
            const glm::vec2 corner01(box.m_minX, box.m_maxZ);
            AddVerticalFace(corner00, corner10, k_ceilingY, k_floorY, repeatSize);
            AddVerticalFace(corner11, corner01, k_ceilingY, k_floorY, repeatSize);
            AddVerticalFace(corner01, corner00, k_ceilingY, k_floorY, repeatSize);
            AddVerticalFace(corner10, corner11, k_ceilingY, k_floorY, repeatSize);
        }

        [[nodiscard]] RenderMesh* CreateMesh() const {
            RenderMeshDescription meshDescription{};
            meshDescription.SetMeshChannelData(RenderMeshChannelType::RMC_Positions, RenderMeshChannelInput<glm::vec3>{m_positions});
            meshDescription.SetMeshChannelData(RenderMeshChannelType::RMC_TexCoords, RenderMeshChannelInput<glm::vec2>{m_uvs});
            meshDescription.SetMeshIndices(std::span<const uint32_t>(m_indices));

            RenderMeshBakeData meshBakeData(RenderMeshBakeDataCreateInfo{&meshDescription});
            return RenderMesh::Create(RenderMeshCreateInfo{&meshBakeData});
        }
    };

    struct TexturePixels {
        uint32_t m_width;
        uint32_t m_height;
        std::vector<std::byte> m_rgba;
    };

    [[nodiscard]] TexturePixels LoadTexturePixels(const std::filesystem::path& path) {
        int width = 0, height = 0, channelsCount = 0;
        stbi_uc* pixels = stbi_load(path.string().c_str(), &width, &height, &channelsCount, STBI_rgb_alpha);
        assert(pixels != nullptr);

        const size_t pixelsSize = static_cast<size_t>(width) * static_cast<size_t>(height) * 4ull;
        std::span<const std::byte> pixelBytes = std::as_bytes(std::span(pixels, pixelsSize));
        TexturePixels texturePixels{static_cast<uint32_t>(width), static_cast<uint32_t>(height),
            std::vector<std::byte>(pixelBytes.begin(), pixelBytes.end())};
        stbi_image_free(pixels);
        return texturePixels;
    }

    [[nodiscard]] TexturePixels GenerateLampPanelPixels() {
        constexpr uint32_t k_size = 64u;
        constexpr uint32_t k_frameWidth = 3u;
        TexturePixels lampPixels{k_size, k_size, std::vector<std::byte>(k_size * k_size * 4u)};
        for (uint32_t y = 0u; y < k_size; y++) {
            for (uint32_t x = 0u; x < k_size; x++) {
                const bool isFrame = x < k_frameWidth || y < k_frameWidth || x >= k_size - k_frameWidth || y >= k_size - k_frameWidth;
                const uint8_t value = isFrame ? 190u : 255u;
                std::byte* pixel = lampPixels.m_rgba.data() + (static_cast<size_t>(y) * k_size + x) * 4u;
                pixel[0] = std::byte{value};
                pixel[1] = std::byte{value};
                pixel[2] = std::byte{value};
                pixel[3] = std::byte{255u};
            }
        }

        return lampPixels;
    }

    [[nodiscard]] std::vector<std::vector<std::byte>> GenerateMipChain(const TexturePixels& texturePixels) {
        std::vector<std::vector<std::byte>> mipChain;
        mipChain.emplace_back(texturePixels.m_rgba);

        uint32_t width = texturePixels.m_width;
        uint32_t height = texturePixels.m_height;
        while (width > 1u || height > 1u) {
            const uint32_t mipWidth = std::max(1u, width / 2u);
            const uint32_t mipHeight = std::max(1u, height / 2u);
            const std::vector<std::byte>& source = mipChain.back();
            std::vector<std::byte> mip(static_cast<size_t>(mipWidth) * mipHeight * 4u);

            for (uint32_t y = 0u; y < mipHeight; y++) {
                for (uint32_t x = 0u; x < mipWidth; x++) {
                    const uint32_t sourceX0 = std::min(x * 2u, width - 1u);
                    const uint32_t sourceX1 = std::min(x * 2u + 1u, width - 1u);
                    const uint32_t sourceY0 = std::min(y * 2u, height - 1u);
                    const uint32_t sourceY1 = std::min(y * 2u + 1u, height - 1u);
                    for (uint32_t channel = 0u; channel < 4u; channel++) {
                        auto sample = [&](uint32_t sampleX, uint32_t sampleY) {
                            return std::to_integer<uint32_t>(source[(static_cast<size_t>(sampleY) * width + sampleX) * 4u + channel]);
                        };
                        const uint32_t sum = sample(sourceX0, sourceY0) + sample(sourceX1, sourceY0) +
                            sample(sourceX0, sourceY1) + sample(sourceX1, sourceY1);
                        mip[(static_cast<size_t>(y) * mipWidth + x) * 4u + channel] = std::byte{static_cast<uint8_t>((sum + 2u) / 4u)};
                    }
                }
            }

            mipChain.emplace_back(std::move(mip));
            width = mipWidth;
            height = mipHeight;
        }

        return mipChain;
    }

    [[nodiscard]] RenderTexture* CreateTexture(const TexturePixels& texturePixels) {
        const std::vector<std::vector<std::byte>> mipChain = GenerateMipChain(texturePixels);
        std::vector<RenderTextureSubresource> subresources;
        subresources.reserve(mipChain.size());
        for (uint32_t mip = 0u; mip < mipChain.size(); mip++)
            subresources.emplace_back(RenderTextureSubresource{mipChain[mip], mip, 0u});

        RenderTextureDescription textureDescription{
            RenderTextureShape::T_2D,
            RenderTextureSourceFormat::R8G8B8A8,
            glm::u32vec2(texturePixels.m_width, texturePixels.m_height),
            1,
            static_cast<uint32_t>(mipChain.size()),
            1,
            true,
            subresources
        };
        RenderTextureBakeData textureBakeData(RenderTextureBakeDataCreateInfo{&textureDescription});

        RenderBakedTextureCreateInfo bakedTextureCreateInfo{
            &textureBakeData,
            RenderTextureSampleDescription(
                RenderTextureSampleFilter::Trilinear,
                RenderTextureSampleAddressMode::Repeat,
                RenderTextureSampleAddressMode::Repeat,
                RenderTextureSampleAddressMode::Repeat
                )
        };
        return RenderBakedTexture::Create(bakedTextureCreateInfo);
    }

    [[nodiscard]] RenderMaterial* CreateUnlitMaterial(GlobalShadersBlob* globalShadersBlob, RenderTexture* texture, const glm::vec4& baseColor) {
        const VulkanRHLUniformBufferLayout* unlitMaterialLayout = UnlitMaterial::GetBufferLayout();
        RenderMaterialCreateInfo materialCreateInfo{};
        materialCreateInfo.AddPassShaders(RenderGeometryPassType::GPT_Opaque,
            RenderMaterialPassShaders(globalShadersBlob->Resolve<UnlitVS>(), globalShadersBlob->Resolve<UnlitFS>()));
        materialCreateInfo.m_materialLayout = unlitMaterialLayout;
        RenderMaterial* material = RenderMaterial::Create(materialCreateInfo);

        material->SetParameter(unlitMaterialLayout->FindResourceIndex("baseColorTexture"), texture);
        material->SetParameter(unlitMaterialLayout->FindResourceIndex("baseColor"), baseColor);
        return material;
    }

    [[nodiscard]] std::vector<WallBox> CreateWallLayout() {
        constexpr float k_halfThickness = k_wallThickness * 0.5f;
        std::vector<WallBox> walls;

        for (const std::vector<glm::ivec2>& polyline : k_wallPolylines) {
            for (size_t pointIndex = 1u; pointIndex < polyline.size(); pointIndex++) {
                const glm::vec2 from = GridToWorld(polyline[pointIndex - 1u]);
                const glm::vec2 to = GridToWorld(polyline[pointIndex]);
                const glm::vec2 segmentMin = glm::min(from, to) - glm::vec2(k_halfThickness);
                const glm::vec2 segmentMax = glm::max(from, to) + glm::vec2(k_halfThickness);
                walls.emplace_back(WallBox{segmentMin.x, segmentMin.y, segmentMax.x, segmentMax.y});
            }
        }

        for (const glm::ivec2& pillarPoint : k_pillarPoints) {
            const glm::vec2 center = GridToWorld(pillarPoint);
            walls.emplace_back(WallBox{center.x - k_pillarHalfSize, center.y - k_pillarHalfSize,
                center.x + k_pillarHalfSize, center.y + k_pillarHalfSize});
        }

        return walls;
    }

    void BuildFloor(MeshBuilder& floorMesh, std::array<MeshBuilder, k_pitSideBandsCount>& pitSideBands, MeshBuilder& pitBottomMesh) {
        constexpr float k_pitBottomY = k_floorY - k_pitDepth;
        const float carpetRepeat = k_carpetRepeatSize.x;

        for (int cellX = 0; cellX < k_cellsCount; cellX++) {
            for (int cellZ = 0; cellZ < k_cellsCount; cellZ++) {
                const glm::vec2 cellMin = GridToWorld(glm::ivec2(cellX, cellZ));
                const glm::vec2 cellMax = cellMin + glm::vec2(k_cellSize);
                if (!IsPitCell(cellX, cellZ)) {
                    floorMesh.AddHorizontalQuad(cellMin.x, cellMin.y, cellMax.x, cellMax.y, k_floorY, k_carpetRepeatSize);
                    continue;
                }

                const glm::vec2 holeMin = cellMin + glm::vec2(k_pitRimWidth);
                const glm::vec2 holeMax = cellMax - glm::vec2(k_pitRimWidth);
                floorMesh.AddHorizontalQuad(cellMin.x, cellMin.y, cellMax.x, holeMin.y, k_floorY, k_carpetRepeatSize);
                floorMesh.AddHorizontalQuad(cellMin.x, holeMax.y, cellMax.x, cellMax.y, k_floorY, k_carpetRepeatSize);
                floorMesh.AddHorizontalQuad(cellMin.x, holeMin.y, holeMin.x, holeMax.y, k_floorY, k_carpetRepeatSize);
                floorMesh.AddHorizontalQuad(holeMax.x, holeMin.y, cellMax.x, holeMax.y, k_floorY, k_carpetRepeatSize);

                const glm::vec2 hole00(holeMin.x, holeMin.y);
                const glm::vec2 hole10(holeMax.x, holeMin.y);
                const glm::vec2 hole11(holeMax.x, holeMax.y);
                const glm::vec2 hole01(holeMin.x, holeMax.y);
                constexpr float k_bandHeight = k_pitDepth / static_cast<float>(k_pitSideBandsCount);
                for (int band = 0; band < k_pitSideBandsCount; band++) {
                    const float bandTopY = k_floorY - static_cast<float>(band) * k_bandHeight;
                    const float bandBottomY = bandTopY - k_bandHeight;
                    MeshBuilder& bandMesh = pitSideBands[band];
                    bandMesh.AddVerticalFace(hole00, hole10, bandTopY, bandBottomY, carpetRepeat);
                    bandMesh.AddVerticalFace(hole10, hole11, bandTopY, bandBottomY, carpetRepeat);
                    bandMesh.AddVerticalFace(hole11, hole01, bandTopY, bandBottomY, carpetRepeat);
                    bandMesh.AddVerticalFace(hole01, hole00, bandTopY, bandBottomY, carpetRepeat);
                }
                pitBottomMesh.AddHorizontalQuad(holeMin.x, holeMin.y, holeMax.x, holeMax.y, k_pitBottomY, k_carpetRepeatSize);
            }
        }
    }

    void AddLampPanels(MeshBuilder& lampMesh) {
        constexpr float k_lampY = k_ceilingY - 0.005f;
        constexpr float k_lampInset = 0.02f;
        const int tilesCount = static_cast<int>(2.0f * k_hallHalfExtent / k_ceilingTileSize);

        for (int tileX = 0; tileX < tilesCount; tileX++) {
            for (int tileZ = 0; tileZ < tilesCount; tileZ++) {
                if (tileX % k_lampTileStep != 1 || tileZ % k_lampTileStep != 1)
                    continue;

                const float minX = -k_hallHalfExtent + static_cast<float>(tileX) * k_ceilingTileSize + k_lampInset;
                const float minZ = -k_hallHalfExtent + static_cast<float>(tileZ) * k_ceilingTileSize + k_lampInset;
                const float maxX = minX + static_cast<float>(k_lampWidthInTiles) * k_ceilingTileSize - 2.0f * k_lampInset;
                const float maxZ = minZ + k_ceilingTileSize - 2.0f * k_lampInset;
                lampMesh.AddQuad(
                    {glm::vec3(minX, k_lampY, minZ), glm::vec3(maxX, k_lampY, minZ), glm::vec3(maxX, k_lampY, maxZ), glm::vec3(minX, k_lampY, maxZ)},
                    {glm::vec2(0.0f, 0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(1.0f, 1.0f), glm::vec2(0.0f, 1.0f)});
            }
        }
    }
}

BackroomsScene::BackroomsScene(RenderScene* renderScene, GlobalShadersBlob* globalShadersBlob)
: m_renderScene(renderScene) {
    const std::filesystem::path assetsDirectory = Photon::Core::PlatformInteractor::GetEngineDirectory() / "Assets/ShowUpScenes/Backrooms";

    MeshBuilder wallMesh{};
    for (const WallBox& wallBox : CreateWallLayout())
        wallMesh.AddWallBox(wallBox, k_wallRepeatSize);

    MeshBuilder floorMesh{};
    std::array<MeshBuilder, k_pitSideBandsCount> pitSideBands{};
    MeshBuilder pitBottomMesh{};
    BuildFloor(floorMesh, pitSideBands, pitBottomMesh);

    MeshBuilder ceilingMesh{};
    ceilingMesh.AddHorizontalQuad(-k_hallHalfExtent, -k_hallHalfExtent, k_hallHalfExtent, k_hallHalfExtent, k_ceilingY, k_ceilingRepeatSize);

    MeshBuilder lampMesh{};
    AddLampPanels(lampMesh);

    struct ElementSource {
        const MeshBuilder* m_meshBuilder;
        TexturePixels m_texturePixels;
        glm::vec4 m_baseColor;
        int m_sharedTextureElement = -1;
    };

    std::vector<ElementSource> elementSources = {
        ElementSource{&wallMesh, LoadTexturePixels(assetsDirectory / k_wallTexturePath), k_wallTint},
        ElementSource{&floorMesh, LoadTexturePixels(assetsDirectory / "carpet/carpet_color.png"), k_carpetTint},
        ElementSource{&ceilingMesh, LoadTexturePixels(assetsDirectory / "ceiling_tiles/ceiling_tiles_color.png"), k_ceilingTint},
        ElementSource{&lampMesh, GenerateLampPanelPixels(), k_lampTint},
        ElementSource{&pitBottomMesh, {}, k_carpetTint * glm::vec4(glm::vec3(k_pitBottomShade), 1.0f), 1},
    };

    for (int band = 0; band < k_pitSideBandsCount; band++) {
        const float bandFraction = static_cast<float>(band) / static_cast<float>(k_pitSideBandsCount - 1);
        const float bandShade = glm::mix(k_pitSideTopShade, k_pitBottomShade, bandFraction);
        elementSources.emplace_back(ElementSource{&pitSideBands[band], {}, k_carpetTint * glm::vec4(glm::vec3(bandShade), 1.0f), 1});
    }

    m_elements.reserve(elementSources.size());
    for (const ElementSource& elementSource : elementSources) {
        SceneElement element{};
        element.m_mesh = elementSource.m_meshBuilder->CreateMesh();
        if (elementSource.m_sharedTextureElement >= 0) {
            element.m_texture = m_elements[elementSource.m_sharedTextureElement].m_texture;
            element.m_ownsTexture = false;
        }
        else {
            element.m_texture = CreateTexture(elementSource.m_texturePixels);
        }
        element.m_material = CreateUnlitMaterial(globalShadersBlob, element.m_texture, elementSource.m_baseColor);

        RenderObjectCreateInfo objectCreateInfo{element.m_mesh, element.m_material, RenderTransform(glm::mat4(1.0f))};
        element.m_objectIdentifier = m_renderScene->AddRenderObject(objectCreateInfo);
        m_elements.emplace_back(element);
    }
}

BackroomsScene::~BackroomsScene() {
    for (auto elementIterator = m_elements.rbegin(); elementIterator != m_elements.rend(); ++elementIterator) {
        SceneElement& element = *elementIterator;
        m_renderScene->RemoveRenderObject(element.m_objectIdentifier);
        delete element.m_material;
        if (element.m_ownsTexture)
            delete element.m_texture;
        delete element.m_mesh;
    }
}
