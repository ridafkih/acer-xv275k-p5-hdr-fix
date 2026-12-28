#pragma once

#include <CoreGraphics/CoreGraphics.h>

enum { BLACKOUT_TABLE_CAPACITY = 1024 };

typedef struct {
    CGDirectDisplayID display;
    uint32_t count;
    CGGammaValue red[BLACKOUT_TABLE_CAPACITY];
    CGGammaValue green[BLACKOUT_TABLE_CAPACITY];
    CGGammaValue blue[BLACKOUT_TABLE_CAPACITY];
} Blackout;

void blackout_begin(Blackout *blackout, CGDirectDisplayID display);
void blackout_end(const Blackout *blackout);
