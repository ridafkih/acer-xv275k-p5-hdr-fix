#include "monitor.h"

enum {
    ACER_VENDOR = 0x0472,
    XV275K_P5_MODEL = 0x0F71,
    MAX_DISPLAYS = 16,
};

CGDirectDisplayID monitor_find(void) {
    CGDirectDisplayID displays[MAX_DISPLAYS];
    uint32_t count = 0;
    if (CGGetOnlineDisplayList(MAX_DISPLAYS, displays, &count) != kCGErrorSuccess) return kCGNullDirectDisplay;
    for (uint32_t i = 0; i < count; i++) {
        if (CGDisplayVendorNumber(displays[i]) == ACER_VENDOR && CGDisplayModelNumber(displays[i]) == XV275K_P5_MODEL) {
            return displays[i];
        }
    }
    return kCGNullDirectDisplay;
}
