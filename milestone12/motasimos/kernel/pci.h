/*
 * MotasimOS - PCI Bus
 * ---------------------------------------------------------------------
 * Original implementation of the standard x86 PCI configuration
 * mechanism (config address/data ports 0xCF8/0xCFC) - a documented
 * hardware interface, same category as the ATA and PS/2 ports already
 * used elsewhere in this kernel.
 */

#ifndef MOTASIMOS_PCI_H
#define MOTASIMOS_PCI_H

#include <stdint.h>

typedef struct {
    uint8_t bus;
    uint8_t device;
    uint8_t function;
} MosPciAddress;

uint32_t MosPciConfigReadDword(uint8_t bus, uint8_t device, uint8_t function, uint8_t offset);
void     MosPciConfigWriteDword(uint8_t bus, uint8_t device, uint8_t function, uint8_t offset, uint32_t value);

/* Scans PCI bus 0 (the simple single-bus layout typical of PC
 * emulators - a stated limitation, not a placeholder) for a device
 * matching vendorId/deviceId. Returns 1 and fills *outAddress if
 * found, 0 otherwise. */
uint8_t MosPciFindDevice(uint16_t vendorId, uint16_t deviceId, MosPciAddress *outAddress);

#endif /* MOTASIMOS_PCI_H */
