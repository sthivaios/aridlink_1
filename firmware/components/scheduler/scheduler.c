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

#include "scheduler.h"
#include "scheduler_internal.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "valve_control.h"

#include <tgmath.h>

/**
 * Parses an irrigation window struct into a UNIX timestamp.
 *
 * @param irrigation_window The irrigation window struct
 * @param now The current UNIX timestamp
 * @returns Returns a UNIX timestamp as time_t.
 */
static time_t parse_into_timestamp(const Irrigation_Window_t irrigation_window,
                                   const time_t now) {
  struct tm t;
  localtime_r(&now, &t);

  t.tm_hour = irrigation_window.start_time / 60;
  t.tm_min = irrigation_window.start_time % 60;
  t.tm_sec = 0;

  return mktime(&t);
}

/**
 * The irrigation scheduler RTOS task.
 *
 * @param pvParameters Task parameters
 */
void irrigation_scheduler(void *pvParameters) {

  static const char *TASK_TAG = "irrigation_scheduler_task";

  // attempt to unload into ram three times
  for (int attempt = 1;; attempt++) {
    const Unload_Schedule_Into_RAM_Status_t status = scheduler_unload_nvs_into_ram();
    if (status == UNLOAD_SCHEDULE_INTO_RAM_SUCCESS ||
        status == UNLOAD_SCHEDULE_INTO_RAM_NVS_UNPOPULATED) {
      break;
        }
    if (attempt == 3) {
      ESP_LOGE(TASK_TAG, "Could not load schedule from NVS, resetting");
      abort();
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }

  // ReSharper disable once CppDFAEndlessLoop
  for (;;) {
    if (scheduler_get_schedule_changed()) {
      // attempt to unload into ram three times
      int attempts_to_unload = 0;
      while (scheduler_unload_nvs_into_ram() != ESP_OK) {
        attempts_to_unload++;
        if (attempts_to_unload > 3) {
          ESP_LOGE(
              TASK_TAG,
              "FATAL ERROR: COULD NOT UNLOAD SCHEDULE FROM NVS! HARD RESET...");
          abort();
        }
      }
      ESP_LOGI(TASK_TAG, "Updated schedule loaded into memory successfully!");
    }

    // clear desired valve states
    valve_control_clear_desired_states();

    // get current time
    time_t now;
    time(&now);

    const Irrigation_Schedule_t *global_parsed_schedule =
        scheduler_get_irrigation_sched_array_pointer();

    for (int i = 0; i < scheduler_get_parsed_schedule_length(); i++) {
      const Irrigation_Window_t irrigation_window =
          (*global_parsed_schedule)[i];
      const time_t irrigation_timestamp =
          parse_into_timestamp(irrigation_window, now);

      if (now >= irrigation_timestamp &&
          now < (irrigation_timestamp + irrigation_window.duration_s)) {
        valve_control_set_desired_state(irrigation_window.valve_id, true);
      }
    }

    int attempts_to_commit = 0;
    while (valve_control_commit_states() != VALVE_CONTROL_OK) {
      if (attempts_to_commit > 3) {
        ESP_LOGE(TASK_TAG, "FATAL ERROR: Failed to commit valve states more "
                           "than 3 times. Hard resetting!");
        abort();
      }
      attempts_to_commit++;
    }

    // cooldown for half a second before scheduling again
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
