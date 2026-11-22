#pragma once

#include "FactoryGlobals.h"
#include "CoreGlobals.h"
#include "RenderShaderResource.h"

struct RenderEnvironmentCreateInfo {
    RenderTexture* m_skyboxTexture;
};

class RenderEnvironment {
public:
    static RenderEnvironment* Create(const RenderEnvironmentCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    void UpdateSkyboxTexture(RenderTexture* skyboxTexture);

    [[nodiscard]] RenderTexture* GetSkyboxTexture() const {
        return m_skyboxTexture;
    }

private:
    RenderTexture* m_skyboxTexture = nullptr;
};

class RenderEnvironmentIdentifier {
public:
    explicit RenderEnvironmentIdentifier(Photon::Result envCreateResult)
    : m_isValid(envCreateResult == Photon::Result::Success) {}

    [[nodiscard]] bool IsValid() const {
        return m_isValid;
    }

private:
    bool m_isValid{};
};
