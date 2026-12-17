/*
 * MotasimOS - PCI Bus
 * ---------------------------------------------------------------------
 * Fully original implementation.
 */

#include "pci.h"
#include "io.h"

#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA    0xCFC

static uint32_t MosPciMakeAddress(uint8_t bus, uint8_t device, uint8_t function, uint8_t offset)
{
    return 0x80000000u |
           ((uint32_t)bus << 16) |
           ((uint32_t)(device & 0x1F) << 11) |
           ((uint32_t)(function & 0x07) << 8) |
           (uint32_t)(offset & 0xFC);
}

uint32_t MosPciConfigReadDword(uint8_t bus, uint8_t device, uint8_t function, uint8_t offset)
{
    MosOutDword(PCI_CONFIG_ADDRESS, MosPciMakeAddress(bus, device, function, offset));
    return MosInDword(PCI_CONFIG_DATA);
}

void MosPciConfigWriteDword(uint8_t bus, uint8_t device, uint8_t function, uint8_t offset, uint32_t value)
{
    MosOutDword(PCI_CONFIG_ADDRESS, MosPciMakeAddress(bus, device, function, offset));
    MosOutDword(PCI_CONFIG_DATA, value);
}

uint8_t MosPciFindDevice(uint16_t vendorId, uint16_t deviceId, MosPciAddress *outAddress)
{
    uint8_t deviceIndex;

    for (deviceIndex = 0; deviceIndex < 32; deviceIndex++) {
        uint32_t idRegister = MosPciConfigReadDword(0, deviceIndex, 0, 0x00);
        uint16_t foundVendor = (uint16_t)(idRegister & 0xFFFFu);
        uint16_t foundDevice = (uint16_t)((idRegister >> 16) & 0xFFFFu);

        if (foundVendor == 0xFFFFu) {
            continue; /* no device present in this slot */
        }
        if (foundVendor == vendorId && foundDevice == deviceId) {
            outAddress->bus = 0;
            outAddress->device = deviceIndex;
            outAddress->function = 0;
            return 1;
        }
    }

    return 0;
}
