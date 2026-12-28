#include "hdr.h"

#include <dlfcn.h>

typedef bool (*IsHDRModeEnabled)(CGDirectDisplayID display);

bool hdr_is_enabled(CGDirectDisplayID display) {
    static IsHDRModeEnabled is_enabled;
    if (!is_enabled) {
        void *skylight = dlopen("/System/Library/PrivateFrameworks/SkyLight.framework/SkyLight", RTLD_LAZY);
        if (skylight) is_enabled = (IsHDRModeEnabled)dlsym(skylight, "SLSDisplayIsHDRModeEnabled");
    }
    return is_enabled && is_enabled(display);
}
