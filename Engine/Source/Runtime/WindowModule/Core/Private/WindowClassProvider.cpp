#include "../Public/WindowClassProvider.h"

WindowClass* WindowClassProvider::CreateCached(const WindowClassDescriptor &desc, InOutCreateParams<Photon::Result>* inOutCreateParams) {
    WindowClassCreateInfo createInfo;
    createInfo.m_desc = desc;
    return WindowClass::Create(createInfo, inOutCreateParams);
}