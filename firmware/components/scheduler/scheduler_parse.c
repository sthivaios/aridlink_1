#include "scheduler.h"
#include "scheduler_internal.h"

#include "freertos/FreeRTOS.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "nvs.h"

#include <tgmath.h>

// the actual global local schedule in ram
static Irrigation_Schedule_t global_parsed_schedule;

// returns a pointer to the parsed irrigation schedule array
const Irrigation_Schedule_t *
scheduler_get_irrigation_sched_array_pointer(void) {
  return &global_parsed_schedule;
}

// the length of the parsed schedule in ram
static int parsed_schedule_length = 0;

int scheduler_get_parsed_schedule_length(void) {
  return parsed_schedule_length;
}

/**
 * Parses a JSON schedule string from the NVS and stores it as an array of
 * structs in RAM.
 *
 * @returns UNLOAD_SCHEDULE_INTO_RAM_SUCCESS if loading into ram succeeded,
 *          UNLOAD_SCHEDULE_INTO_RAM_NVS_FAILED if some NVS action such as
 * reading failed, UNLOAD_SCHEDULE_INTO_RAM_PARSING_FAILED if cJSON failed to
 * parse the string, UNLOAD_SCHEDULE_INTO_RAM_TIME_PARSING_FAILED if parsing the
 * time strings like "06:00" failed.
 */
Unload_Schedule_Into_RAM_Status_t scheduler_unload_nvs_into_ram() {
  static const char *TASK_TAG = "schedule_parser";

  ESP_LOGI(
      TASK_TAG,
      "This function was probably called because there has been a change in "
      "the schedule. Will now attempt to load the schedule into memory...");

  // initialize nvs variables and buffers and handles and stuff
  char current_schedule_json[CONFIG_ALIM_RESPONSE_BUFFER_SIZE];

  // initialize local irrigation window buffer
  Irrigation_Window_t local_buf[64];
  int head_in_array = 0;

  // nvs handle
  nvs_handle_t handle;

  // root cJSON object
  cJSON *root = NULL;

  // flag so that cleanup knows to clean nvs if it opened successfully
  bool nvs_opened = false;

  // the return value. instead of returning directly, in this function i change
  // this return value and then use `goto cleanup` which returns the value but
  // also makes sure the other cleanup stuff is also done
  Unload_Schedule_Into_RAM_Status_t return_value =
      UNLOAD_SCHEDULE_INTO_RAM_SUCCESS;

  // attempt to open nvs session
  if (nvs_open("aridlink_sched", NVS_READWRITE, &handle) != ESP_OK) {
    ESP_LOGE(TASK_TAG, "Cannot open session with NVS!");
    return_value = UNLOAD_SCHEDULE_INTO_RAM_NVS_FAILED;
    goto cleanup;
  }

  // mark nvs as opened so the cleanup code knows to close it
  nvs_opened = true;

  // get schedule json string from nvs
  size_t len = sizeof(current_schedule_json);
  const esp_err_t get_schedule_from_nvs_result =
      nvs_get_str(handle, "current_sched", current_schedule_json, &len);
  if (get_schedule_from_nvs_result == ESP_ERR_NVS_NOT_FOUND) {
    return_value = UNLOAD_SCHEDULE_INTO_RAM_NVS_UNPOPULATED;
    goto cleanup;
  }
  if (get_schedule_from_nvs_result != ESP_OK) {
    ESP_LOGE(TASK_TAG, "Cannot load schedule from NVS!");
    return_value = UNLOAD_SCHEDULE_INTO_RAM_NVS_FAILED;
    goto cleanup;
  }

  // get root array and length
  root = cJSON_Parse(current_schedule_json);
  if (root == NULL) {
    return_value = UNLOAD_SCHEDULE_INTO_RAM_PARSING_FAILED;
    goto cleanup;
  }
  const int array_length = cJSON_GetArraySize(root);

  parsed_schedule_length = 0;

  // iterate through the array
  for (int i = 0; i < array_length; i++) {
    // grab object from array
    cJSON *item = cJSON_GetArrayItem(root, i);

    // skip to next object if its null
    if (item == NULL) {
      continue;
    }

    // parse time and skip to next object if it cant
    cJSON *start_time = cJSON_GetArrayItem(item, 0);
    if (start_time == NULL) {
      continue;
    }

    // parse duration and skip to next object if it cant
    cJSON *duration_seconds = cJSON_GetArrayItem(item, 1);
    if (duration_seconds == NULL) {
      continue;
    }

    // parse valve and skip to next object if it cant
    cJSON *valve_id = cJSON_GetArrayItem(item, 2);
    if (valve_id == NULL) {
      continue;
    }

    const Irrigation_Window_t irrigation_window = {
        .duration_s = duration_seconds->valueint,
        .start_time = start_time->valueint,
        .valve_id = valve_id->valueint,
    };

    // store the parsed schedule window into the schedule array
    local_buf[head_in_array] = irrigation_window;
    head_in_array++;
  }

  // store the parsed schedule into the global buffer
  memcpy((void *)global_parsed_schedule, local_buf,
         sizeof(Irrigation_Window_t) * head_in_array);
  parsed_schedule_length = head_in_array;

  // reset schedule changed flag since it was handled here
  scheduler_set_schedule_changed(false);

cleanup:
  // delete the json root object
  cJSON_Delete((cJSON *)root);

  // close nvs if it opened
  if (nvs_opened) {
    nvs_close(handle);
  }

  return return_value;
}