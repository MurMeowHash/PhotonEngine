#pragma once

#include <vector>
#include "Proxy/RenderObject.h"

class RenderScene;
class RenderMesh;
class RenderMaterial;
class RenderTexture;
class GlobalShadersBlob;

class BackroomsScene {
public:
    BackroomsScene(RenderScene* renderScene, GlobalShadersBlob* globalShadersBlob);
    ~BackroomsScene();

    BackroomsScene(const BackroomsScene&) = delete;
    BackroomsScene& operator=(const BackroomsScene&) = delete;

private:
    struct SceneElement {
        RenderMesh* m_mesh = nullptr;
        RenderTexture* m_texture = nullptr;
        RenderMaterial* m_material = nullptr;
        bool m_ownsTexture = true;
        RenderObjectIdentifier m_objectIdentifier = RenderObjectIdentifier::Invalid();
    };

    RenderScene* m_renderScene = nullptr;
    std::vector<SceneElement> m_elements;
};
