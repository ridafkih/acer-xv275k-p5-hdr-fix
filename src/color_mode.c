#include "color_mode.h"

#include "blackout.h"
#include "ddc.h"
#include "monitor.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

enum {
    COLOR_MODE = 0xE2,
    MODE_STANDARD = 0x00,
    MODE_HDR = 0x0B,
    SWITCH_ATTEMPTS = 3,
};

static const uint64_t CONFIRM_TIMEOUT_NS = 1500000000;

static bool is_supported_model(DDCMonitor monitor) {
    char capabilities[8192];
    return ddc_capabilities(monitor, capabilities, sizeof capabilities) &&
           strstr(capabilities, "model(XV275K P5)");
}

static bool wait_for_mode(DDCMonitor monitor, uint16_t mode) {
    uint64_t deadline = clock_gettime_nsec_np(CLOCK_MONOTONIC) + CONFIRM_TIMEOUT_NS;
    while (clock_gettime_nsec_np(CLOCK_MONOTONIC) < deadline) {
        DDCValue value;
        if (ddc_get(monitor, COLOR_MODE, &value) == DDC_OK && value.current == mode) return true;
    }
    return false;
}

static bool switch_mode(DDCMonitor monitor, uint16_t mode) {
    for (int attempt = 0; attempt < SWITCH_ATTEMPTS; attempt++) {
        if (ddc_set(monitor, COLOR_MODE, mode) && wait_for_mode(monitor, mode)) return true;
    }
    fprintf(stderr, "color mode did not become %02X\n", mode);
    return false;
}

bool color_mode_reselect_hdr(void) {
    CGDirectDisplayID display = monitor_find();
    if (display == kCGNullDirectDisplay) return false;

    DDCMonitor monitor = ddc_open_external();
    if (!monitor) return false;

    bool reselected = false;
    if (is_supported_model(monitor)) {
        Blackout blackout;
        blackout_begin(&blackout, display);
        bool left = switch_mode(monitor, MODE_STANDARD);
        bool returned = switch_mode(monitor, MODE_HDR);
        blackout_end(&blackout);
        reselected = left && returned;
    }
    CFRelease(monitor);
    return reselected;
}
