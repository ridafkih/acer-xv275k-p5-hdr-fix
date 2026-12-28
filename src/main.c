#include "ddc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int usage(void) {
    fputs("usage: unband get <code> | scan | caps\n", stderr);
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

static int scan(DDCMonitor monitor) {
    for (int code = 0; code <= 0xFF; code++) print_value(monitor, (uint8_t)code);
    return 0;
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
    bool get = !strcmp(argv[1], "get") && argc == 3 && parse_hex(argv[2], 0xFF, &code);
    bool scanning = !strcmp(argv[1], "scan") && argc == 2;
    bool caps = !strcmp(argv[1], "caps") && argc == 2;
    if (!get && !scanning && !caps) return usage();

    DDCMonitor monitor = ddc_open_external();
    if (!monitor) {
        fputs("no external monitor answered\n", stderr);
        return 1;
    }

    int result = get ? print_value(monitor, (uint8_t)code) : scanning ? scan(monitor) : print_capabilities(monitor);
    CFRelease(monitor);
    return result;
}
