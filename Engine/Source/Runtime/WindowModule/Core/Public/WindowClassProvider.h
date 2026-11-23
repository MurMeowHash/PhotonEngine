#pragma once

#include "WindowClass.h"
#include "WindowClassDescriptor.h"
#include "Pooling/CacheProvider.h"

class WindowClassProvider : public CacheProvider<WindowClass, WindowClassDescriptor> {
protected:
    WindowClass* CreateCached(const WindowClassDescriptor &desc, InOutCreateParams<Photon::Result>* inOutCreateParams) override;
};