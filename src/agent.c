#include "agent.h"

#include "color_mode.h"
#include "hdr.h"
#include "monitor.h"

#include <CoreFoundation/CoreFoundation.h>
#include <stdarg.h>
#include <stdio.h>
#include <time.h>

enum { FIX_ATTEMPTS = 10 };

static const CFTimeInterval SETTLE_SECONDS = 1.0;
static const CFTimeInterval RETRY_SECONDS = 1.0;
static const CFTimeInterval IDLE_SECONDS = 1.0e9;

static CFRunLoopTimerRef timer;
static bool needs_fix = true;
static int attempts;

static void log_line(const char *format, ...) {
    char clock[24];
    time_t now = time(NULL);
    strftime(clock, sizeof clock, "%F %T", localtime(&now));
    printf("%s ", clock);
    va_list arguments;
    va_start(arguments, format);
    vprintf(format, arguments);
    va_end(arguments);
    putchar('\n');
}

static void check_after(CFTimeInterval seconds) {
    CFRunLoopTimerSetNextFireDate(timer, CFAbsoluteTimeGetCurrent() + seconds);
}

static void check(CFRunLoopTimerRef fired, void *context) {
    (void)fired;
    (void)context;
    CGDirectDisplayID display = monitor_find();
    if (display == kCGNullDirectDisplay || !hdr_is_enabled(display)) {
        if (!needs_fix) log_line("monitor disconnected or HDR off");
        needs_fix = true;
        attempts = 0;
        return;
    }
    if (!needs_fix) return;

    if (color_mode_reselect_hdr()) {
        log_line("HDR color mode selected again");
        needs_fix = false;
        attempts = 0;
    } else if (++attempts < FIX_ATTEMPTS) {
        check_after(RETRY_SECONDS);
    } else {
        log_line("gave up after %d attempts", attempts);
        needs_fix = false;
        attempts = 0;
    }
}

static void display_changed(CGDirectDisplayID display, CGDisplayChangeSummaryFlags flags, void *context) {
    (void)context;
    if (flags & kCGDisplayBeginConfigurationFlag) return;
    log_line("display %u changed, flags %X", display, flags);
    if (flags & (kCGDisplayAddFlag | kCGDisplayRemoveFlag)) {
        if (!CGDisplayIsBuiltin(display)) {
            needs_fix = true;
            attempts = 0;
        }
    }
    check_after(SETTLE_SECONDS);
}

int agent_run(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    timer = CFRunLoopTimerCreate(kCFAllocatorDefault, CFAbsoluteTimeGetCurrent(), IDLE_SECONDS, 0, 0, check, NULL);
    CFRunLoopAddTimer(CFRunLoopGetMain(), timer, kCFRunLoopCommonModes);
    if (CGDisplayRegisterReconfigurationCallback(display_changed, NULL) != kCGErrorSuccess) {
        fputs("could not listen for display changes\n", stderr);
        return 1;
    }
    log_line("started");
    CFRunLoopRun();
    return 0;
}
