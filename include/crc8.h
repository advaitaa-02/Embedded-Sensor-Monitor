/**
 * @file crc8.h
 * @brief CRC-8/MAXIM implementation (polynomial 0x31)
 *
 * Lookup-table based CRC for fast frame integrity checks.
 */
#ifndef CRC8_H
#define CRC8_H

#include <stdint.h>

#define CRC8_POLYNOMIAL  0x31
#define CRC8_INIT        0x00

uint8_t crc8_compute(const uint8_t *data, uint16_t length);
uint8_t crc8_update(uint8_t crc, uint8_t byte);

#endif /* CRC8_H */
