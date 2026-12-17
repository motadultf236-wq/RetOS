/*
 * MotasimOS - I/O Port Helpers
 * ---------------------------------------------------------------------
 * Thin wrappers around the x86 IN/OUT instructions, used by hardware
 * drivers (PS/2 controller, etc). Fully original implementation.
 */

#ifndef MOTASIMOS_IO_H
#define MOTASIMOS_IO_H

#include <stdint.h>

static inline void MosOutByte(uint16_t port, uint8_t value)
{
    __asm__ __volatile__("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t MosInByte(uint16_t port)
{
    uint8_t value;
    __asm__ __volatile__("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void MosOutWord(uint16_t port, uint16_t value)
{
    __asm__ __volatile__("outw %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint16_t MosInWord(uint16_t port)
{
    uint16_t value;
    __asm__ __volatile__("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void MosOutDword(uint16_t port, uint32_t value)
{
    __asm__ __volatile__("outl %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint32_t MosInDword(uint16_t port)
{
    uint32_t value;
    __asm__ __volatile__("inl %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

#endif /* MOTASIMOS_IO_H */
