#include "blackout.h"

#include <unistd.h>

enum {
    DARKEN_US = 80000,
    PICTURE_SETTLE_US = 400000,
};

void blackout_begin(Blackout *blackout, CGDirectDisplayID display) {
    blackout->display = display;
    blackout->count = 0;
    if (CGGetDisplayTransferByTable(display, BLACKOUT_TABLE_CAPACITY, blackout->red, blackout->green, blackout->blue,
                                    &blackout->count) != kCGErrorSuccess) {
        blackout->count = 0;
        return;
    }
    CGSetDisplayTransferByFormula(display, 0, 0, 1, 0, 0, 1, 0, 0, 1);
    usleep(DARKEN_US);
}

void blackout_end(const Blackout *blackout) {
    if (!blackout->count) return;
    usleep(PICTURE_SETTLE_US);
    CGSetDisplayTransferByTable(blackout->display, blackout->count, blackout->red, blackout->green, blackout->blue);
}
