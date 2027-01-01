/*
 * Copyright (C) 2026 Stratos Thivaios <me@sthivaios.dev>
 *
 * This file is part of the AridLink 1 Firmware.
 *
 * AridLink 1 Firmware is free software: you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * AridLink 1 Firmware is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with AridLink 1 Firmware. If not, see <https://www.gnu.org/licenses/>.
 */

#include "aridlink_common.h"

#include "bootloader_random.h"
#include "esp_random.h"

#include <stdio.h>

void random_hex_generator(char *out, const size_t n) {
  // enable esp-idf's bullshit generator
  bootloader_random_enable();
  // generate some hex bullshit
  for (size_t i = 0; i < n; i++) {
    sprintf(out + 2 * i, "%02x", (uint8_t)esp_random());
  }
  // disable esp-idf's bullshit generator
  bootloader_random_disable();
}