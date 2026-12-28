#include "ddc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

enum {
    COLOR_MODE = 0xE2,
    COLOR_MODE_STANDARD = 0x00,
    COLOR_MODE_HDR = 0x0B,
    MODE_SETTLE_SECONDS = 3,
    MODE_ATTEMPTS = 3,
};

static int usage(void) {
    fputs("usage: unband get <code> | set <code> <value> | scan | watch | caps | fix\n", stderr);
    return 64;
}

static bool parse_hex(const char *text, unsigned long limit, unsigned long *number) {
    char *end;
    *number = strtoul(text, &end, 16);
    return *text && !*end && *number <= limit;
}

static int print_value(DDCMonitor monitor, uint8_t code) {
    DDCValue value;
    DDCStatus status = ddc_get(monitor, code, &value);
    if (status == DDC_OK) {
        printf("%02X current=%04X maximum=%04X\n", code, value.current, value.maximum);
        return 0;
    }
    fprintf(stderr, "%02X %s\n", code, status == DDC_UNSUPPORTED ? "unsupported" : "no reply");
    return 1;
}

static int set_value(DDCMonitor monitor, uint8_t code, uint16_t value) {
    if (!ddc_set(monitor, code, value)) {
        fprintf(stderr, "%02X write failed\n", code);
        return 1;
    }
    return print_value(monitor, code);
}

static bool switch_color_mode(DDCMonitor monitor, uint16_t mode) {
    for (int attempt = 0; attempt < MODE_ATTEMPTS; attempt++) {
        ddc_set(monitor, COLOR_MODE, mode);
        sleep(MODE_SETTLE_SECONDS);
        DDCValue value;
        if (ddc_get(monitor, COLOR_MODE, &value) == DDC_OK && value.current == mode) return true;
    }
    fprintf(stderr, "color mode did not become %02X\n", mode);
    return false;
}

static int fix(DDCMonitor monitor) {
    bool left = switch_color_mode(monitor, COLOR_MODE_STANDARD);
    bool returned = switch_color_mode(monitor, COLOR_MODE_HDR);
    if (!left || !returned) return 1;
    puts("HDR color mode selected again");
    return 0;
}

static int scan(DDCMonitor monitor) {
    for (int code = 0; code <= 0xFF; code++) print_value(monitor, (uint8_t)code);
    return 0;
}

static void print_change(uint8_t code, uint16_t before, uint16_t after) {
    char clock[16];
    time_t now = time(NULL);
    strftime(clock, sizeof clock, "%H:%M:%S", localtime(&now));
    printf("%s %02X %04X -> %04X\n", clock, code, before, after);
}

static bool echoes_previous_reply(DDCMonitor monitor, uint8_t code) {
    const uint8_t references[] = {0x10, 0x12};
    for (size_t i = 0; i < sizeof references; i++) {
        DDCValue reference, value;
        if (ddc_get(monitor, references[i], &reference) != DDC_OK) return false;
        if (ddc_get(monitor, code, &value) != DDC_OK) return false;
        if ((value.current & 0xFF) != (reference.current & 0xFF)) return false;
    }
    return true;
}

static int watch(DDCMonitor monitor) {
    uint8_t codes[256];
    uint16_t known[256];
    size_t count = 0;
    for (int code = 0; code <= 0xFF; code++) {
        DDCValue value;
        if (ddc_get(monitor, (uint8_t)code, &value) != DDC_OK) continue;
        if (echoes_previous_reply(monitor, (uint8_t)code)) {
            printf("skipping %02X, it echoes the previous reply\n", code);
            continue;
        }
        codes[count] = (uint8_t)code;
        known[count++] = value.current;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("watching %zu controls\n", count);

    for (;;) {
        for (size_t i = 0; i < count; i++) {
            DDCValue value;
            if (ddc_get(monitor, codes[i], &value) != DDC_OK || value.current == known[i]) continue;
            print_change(codes[i], known[i], value.current);
            known[i] = value.current;
        }
    }
}

static int print_capabilities(DDCMonitor monitor) {
    char text[8192];
    if (!ddc_capabilities(monitor, text, sizeof text)) {
        fputs("no capabilities reply\n", stderr);
        return 1;
    }
    puts(text);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) return usage();

    unsigned long code = 0;
    unsigned long value = 0;
    bool get = !strcmp(argv[1], "get") && argc == 3 && parse_hex(argv[2], 0xFF, &code);
    bool set = !strcmp(argv[1], "set") && argc == 4 && parse_hex(argv[2], 0xFF, &code) &&
               parse_hex(argv[3], 0xFFFF, &value);
    bool scanning = !strcmp(argv[1], "scan") && argc == 2;
    bool watching = !strcmp(argv[1], "watch") && argc == 2;
    bool caps = !strcmp(argv[1], "caps") && argc == 2;
    bool fixing = !strcmp(argv[1], "fix") && argc == 2;
    if (!get && !set && !scanning && !watching && !caps && !fixing) return usage();

    DDCMonitor monitor = ddc_open_external();
    if (!monitor) {
        fputs("no external monitor answered\n", stderr);
        return 1;
    }

    int result;
    if (get) result = print_value(monitor, (uint8_t)code);
    else if (set) result = set_value(monitor, (uint8_t)code, (uint16_t)value);
    else if (scanning) result = scan(monitor);
    else if (watching) result = watch(monitor);
    else if (fixing) result = fix(monitor);
    else result = print_capabilities(monitor);
    CFRelease(monitor);
    return result;
}
