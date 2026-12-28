#pragma once

#include <CoreFoundation/CoreFoundation.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef CFTypeRef DDCMonitor;

typedef struct {
    uint16_t current;
    uint16_t maximum;
} DDCValue;

typedef enum {
    DDC_OK,
    DDC_UNSUPPORTED,
    DDC_NO_REPLY,
} DDCStatus;

DDCMonitor ddc_open_external(void);
DDCStatus ddc_get(DDCMonitor monitor, uint8_t code, DDCValue *value);
bool ddc_set(DDCMonitor monitor, uint8_t code, uint16_t value);
bool ddc_capabilities(DDCMonitor monitor, char *text, size_t capacity);
