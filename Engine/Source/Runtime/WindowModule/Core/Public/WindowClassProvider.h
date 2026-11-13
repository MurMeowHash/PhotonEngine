#pragma once

#include "WindowClass.h"
#include "WindowClassDescriptor.h"
#include "Caches/CacheProvider.h"

class WindowClassProvider : public CacheProvider<WindowClass, WindowClassDescriptor> {
protected:
    WindowClass* CreateCached(const WindowClassDescriptor &desc, void *allocatedMemory) override;
};