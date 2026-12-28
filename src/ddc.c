#include "ddc.h"

#include <IOKit/IOKitLib.h>
#include <string.h>
#include <unistd.h>

extern CFTypeRef IOAVServiceCreateWithService(CFAllocatorRef allocator, io_service_t service);
extern IOReturn IOAVServiceReadI2C(CFTypeRef service, uint32_t chip, uint32_t offset, void *buffer, uint32_t size);
extern IOReturn IOAVServiceWriteI2C(CFTypeRef service, uint32_t chip, uint32_t offset, void *buffer, uint32_t size);

enum {
    CHIP_ADDRESS = 0x37,
    HOST_ADDRESS = 0x51,
    DISPLAY_WRITE_ADDRESS = 0x6E,
    REPLY_CHECKSUM_SEED = 0x50,
    LENGTH_FLAG = 0x80,
    ATTEMPTS = 4,
    REPLY_DELAY_US = 60000,
    WRITE_DELAY_US = 100000,
    MAX_PAYLOAD = 35,
};

static uint8_t checksum(uint8_t seed, const uint8_t *bytes, size_t count) {
    for (size_t i = 0; i < count; i++) seed ^= bytes[i];
    return seed;
}

static bool send_payload(DDCMonitor monitor, const uint8_t *payload, uint8_t length) {
    uint8_t packet[8];
    if (length + 2u > sizeof packet) return false;
    packet[0] = LENGTH_FLAG | length;
    memcpy(packet + 1, payload, length);
    packet[length + 1] = checksum(DISPLAY_WRITE_ADDRESS ^ HOST_ADDRESS, packet, length + 1u);
    return IOAVServiceWriteI2C(monitor, CHIP_ADDRESS, HOST_ADDRESS, packet, length + 2u) == kIOReturnSuccess;
}

static int read_payload(DDCMonitor monitor, uint8_t *payload, uint32_t expected) {
    uint8_t packet[MAX_PAYLOAD + 3] = {0};
    if (IOAVServiceReadI2C(monitor, CHIP_ADDRESS, HOST_ADDRESS, packet, expected + 3) != kIOReturnSuccess) return -1;
    if (packet[0] != DISPLAY_WRITE_ADDRESS || !(packet[1] & LENGTH_FLAG)) return -1;
    uint8_t length = packet[1] & ~LENGTH_FLAG;
    if (length > expected) return -1;
    if (checksum(REPLY_CHECKSUM_SEED, packet, length + 2u) != packet[length + 2]) return -1;
    memcpy(payload, packet + 2, length);
    return length;
}

static int request(DDCMonitor monitor, const uint8_t *command, uint8_t length, uint8_t *reply, uint32_t expected) {
    if (!send_payload(monitor, command, length)) return -1;
    usleep(REPLY_DELAY_US);
    return read_payload(monitor, reply, expected);
}

static bool is_external(io_service_t service) {
    CFTypeRef location = IORegistryEntryCreateCFProperty(service, CFSTR("Location"), kCFAllocatorDefault, 0);
    if (!location) return false;
    bool external = CFEqual(location, CFSTR("External"));
    CFRelease(location);
    return external;
}

DDCMonitor ddc_open_external(void) {
    io_iterator_t iterator;
    CFMutableDictionaryRef matching = IOServiceMatching("DCPAVServiceProxy");
    if (IOServiceGetMatchingServices(kIOMainPortDefault, matching, &iterator) != KERN_SUCCESS) return NULL;

    DDCMonitor found = NULL;
    io_service_t service;
    while ((service = IOIteratorNext(iterator))) {
        if (!found && is_external(service)) {
            DDCMonitor candidate = IOAVServiceCreateWithService(kCFAllocatorDefault, service);
            DDCValue brightness;
            if (candidate && ddc_get(candidate, 0x10, &brightness) == DDC_OK) found = candidate;
            else if (candidate) CFRelease(candidate);
        }
        IOObjectRelease(service);
    }
    IOObjectRelease(iterator);
    return found;
}

DDCStatus ddc_get(DDCMonitor monitor, uint8_t code, DDCValue *value) {
    const uint8_t command[] = {0x01, code};
    for (int attempt = 0; attempt < ATTEMPTS; attempt++) {
        uint8_t reply[8];
        int length = request(monitor, command, sizeof command, reply, sizeof reply);
        if (length != sizeof reply || reply[0] != 0x02 || reply[2] != code) continue;
        if (reply[1] != 0) return DDC_UNSUPPORTED;
        value->maximum = (uint16_t)(reply[4] << 8 | reply[5]);
        value->current = (uint16_t)(reply[6] << 8 | reply[7]);
        return DDC_OK;
    }
    return DDC_NO_REPLY;
}

bool ddc_set(DDCMonitor monitor, uint8_t code, uint16_t value) {
    const uint8_t command[] = {0x03, code, (uint8_t)(value >> 8), (uint8_t)value};
    bool sent = send_payload(monitor, command, sizeof command);
    usleep(WRITE_DELAY_US);
    return sent;
}

bool ddc_capabilities(DDCMonitor monitor, char *text, size_t capacity) {
    size_t offset = 0;
    while (offset + MAX_PAYLOAD < capacity) {
        const uint8_t command[] = {0xF3, (uint8_t)(offset >> 8), (uint8_t)offset};
        uint8_t reply[MAX_PAYLOAD];
        int length = -1;
        for (int attempt = 0; attempt < ATTEMPTS; attempt++) {
            length = request(monitor, command, sizeof command, reply, sizeof reply);
            if (length >= 3 && reply[0] == 0xE3 && (reply[1] << 8 | reply[2]) == (int)offset) break;
            length = -1;
        }
        if (length < 0) return false;
        if (length == 3) {
            text[offset] = '\0';
            return offset > 0;
        }
        memcpy(text + offset, reply + 3, (size_t)length - 3);
        offset += (size_t)length - 3;
    }
    return false;
}
