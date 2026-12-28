#ifndef ARIDLINK_COMMON_H
#define ARIDLINK_COMMON_H

#include "stddef.h"

#define STANDARD_IMEI_LENGTH             15
#define STANDARD_IMEI_LENGTH_W_NULTERM   (STANDARD_IMEI_LENGTH + 1)

// macros
#define ARIDLINK_SEC_TO_MS(x)   ((x) * 1000UL)
#define ARIDLINK_MIN_TO_MS(x)   ((x) * 60UL * 1000UL)
#define ARIDLINK_HOUR_TO_MS(x)  ((x) * 3600UL * 1000UL)

// functions

/**
 * Random Hex Bullshit Generator Pro Max
 *
 * Generates a random hex string of size n
 * @param out Buffer to write the hex string to - size should be (2*n + 1) bytes
 * @param n Size of hex string in bytes
 */
void random_hex_generator(char *out, const size_t n);

#endif // ARIDLINK_COMMON_H