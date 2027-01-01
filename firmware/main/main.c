/*
 * Copyright (C) 2026 Stratos Thivaios <me@sthivaios.dev>
 *
 * This file is part of the AridLink 1 Firmware.
 *
 * AridLink 1 Firmware is free software: you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as published
 * by the Free  Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * AridLink 1 Firmware is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with AridLink 1 Firmware. If not, see <https://www.gnu.org/licenses/>.f
 */

#include "alim.h"
#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_sntp.h"
#include "lte.h"
#include "memlog.h"
#include "nvs_flash.h"
#include "portmacro.h"
#include "provisioner.h"
#include "scheduler.h"
#include "valve_control.h"

#include <time.h>

static const char *TAG = "main_task_pro_max_ultra";
static TaskHandle_t fetch_task_handle = nullptr;
static TaskHandle_t scheduler_task_handle = nullptr;

// ReSharper disable once CppUseInternalLinkage <-- make CLion shut up about
// making this func static
void app_main(void) {
  ESP_LOGI(TAG,
           "AridLink 1 Firmware starting... | fw v%s | idf %s | built %s %s",
           esp_app_get_description()->version, esp_get_idf_version(), __DATE__,
           __TIME__);

  // set modem gpio direction
  gpio_set_direction(GPIO_NUM_4, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_17, GPIO_MODE_OUTPUT);
  gpio_set_level(GPIO_NUM_4, 0);
  gpio_set_level(GPIO_NUM_17, 0);

  valve_control_init();

  // Initialize NVS stuff
  ESP_LOGI(TAG, "Initializing NVS...");
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
      ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
  }
  ESP_ERROR_CHECK(ret);

  // set timezone to utc
  setenv("TZ", "UTC", 1);
  tzset();

  // init network interface stuff
  ESP_LOGI(TAG, "Initializing networking...");
  esp_netif_init();
  esp_event_loop_create_default();
  lte_init();

  // provision device
  const Provisioning_Status_T provisioning_results = provision_device();
  if (provisioning_results == PROVISIONING_ALREADY_PROVISIONED) {
    ESP_LOGI(TAG, "Device already provisioned on server: %s",
             CONFIG_ALIM_DEVELOPMENT_HOSTNAME);
  } else if (provisioning_results != PROVISIONING_OK) {
    ESP_LOGE(TAG, "FATAL: FAILED TO PROVISION DEVICE - HARD RESETTING...");
    abort();
  } else {
    ESP_LOGW(TAG, "------------------------------------------------");
    ESP_LOGW(TAG, "ACTIVATION SUCCESSFUL ON SERVER: %s",
             CONFIG_ALIM_DEVELOPMENT_HOSTNAME);
    ESP_LOGI(TAG, "REBOOTING...");
    esp_restart();
  };

#ifdef CONFIG_MEMLOG_TASK_ENABLED
  init_telemetry_uart();
  xTaskCreate(telemetry_task, "telemetry", 2048, NULL, 5, NULL);
#endif

  // create fetch task
  BaseType_t const fetch_task_returned =
      xTaskCreate(fetch_task, "INTERNET_STUFF_FETCH_TASK", 12288, NULL, 1,
                  &fetch_task_handle);

  // explode completely if task couldnt be created
  if (fetch_task_returned != pdPASS) {
    // TODO: Fix error handling: dont abort but fall back to local schedule if
    // fetch task cant be created after 4 abort() calls
    ESP_LOGE(TAG, "FATAL: FAILED TO CREATE FETCH TASK - HARD RESETTING...");
    abort();
  } else {
    ESP_LOGI(TAG, "Fetch RTOS task created successfully!");
  }

  // create scheduler task
  BaseType_t const scheduler_task_returned =
      xTaskCreate(irrigation_scheduler, "IRRIGATION_SCHEDULER_TASK", 8192, NULL,
                  20, &scheduler_task_handle);

  // explode completely if task couldnt be created
  if (scheduler_task_returned != pdPASS) {
    ESP_LOGE(TAG, "FATAL: FAILED TO CREATE SCHEDULER TASK - HARD RESETTING...");
    abort();
  } else {
    ESP_LOGI(TAG, "Scheduler RTOS task created successfully!");
  }
}
