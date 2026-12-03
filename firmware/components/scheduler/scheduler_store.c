#include "scheduler.h"
#include "scheduler_internal.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "nvs.h"

#include <tgmath.h>

// flag to indicate if the schedule on alim is different from the local one
volatile static bool schedule_changed = false;

// size for buffers holding schedule version strings
static size_t schedule_version_size = SCHEDULE_VERSION_SIZE;

void scheduler_set_schedule_changed(const bool changed) {
  schedule_changed = changed;
}
bool scheduler_get_schedule_changed() {
  return schedule_changed;
}

/**
 * Parses an AWS IoT shadow JSON string, and stores the schedule as a JSON
 * string into NVS.
 *
 * @param json The JSON sting of the entire device shadow
 * @returns LOAD_JSON_TO_NVS_SUCCESS if writing the new schedule to NVS
 * succeeded, LOAD_JSON_TO_NVS_PARSING_FAILED if cJSON failed to parse the AWS
 * shadow, LOAD_JSON_TO_NVS_WRITE_TO_NVS_FAILED if writing the new schedule to
 * NVS failed.
 */
Load_JSON_To_NVS_Status_t scheduler_load_from_json_to_nvs(const char *json) {
  static const char *TASK_TAG = "json_parser_into_nvs";

  ESP_LOGI(TASK_TAG, "Hello from scheduler_load_from_json_to_nvs!");

  Load_JSON_To_NVS_Status_t return_value = LOAD_JSON_TO_NVS_SUCCESS;

  // buffer for current schedule
  char schedule_string[CONFIG_ALIM_RESPONSE_BUFFER_SIZE];

  // buffer for the version string of the old schedule - this is retrieved from
  // NVS
  char old_schedule_version[schedule_version_size];

  // root cJSON object
  cJSON *root = cJSON_Parse(json);

  // schedule version from json response - this is defined up here so that the
  // `cleanup:` label doesnt whine about it being uninitialized so i init it to
  // null here but the actual value is a little later here
  char *schedule_version = NULL;

  // flag for whether nvs opened so that cleanup knows to close it + the nvs
  // handle!
  bool nvs_opened = false;
  nvs_handle_t handle;

  // explode if the root cjson object wasn't inited properly
  if (root == NULL) {
    return_value = LOAD_JSON_TO_NVS_PARSING_FAILED;
    goto cleanup;
  }

  // get the schedule version from the json response - stores it in
  // `schedule_version` which is later checked against the one from nvs
  const cJSON *schedule_version_object =
      cJSON_GetObjectItem(root, "schedule_version");
  schedule_version = cJSON_PrintUnformatted(schedule_version_object);

  // get the actual schedule json item
  cJSON *schedule = cJSON_GetObjectItem(root, "schedule");
  if (schedule == NULL) {
    return_value = LOAD_JSON_TO_NVS_PARSING_FAILED;
    goto cleanup;
  }

  // print the json as a string into `schedule_string` (we store this in NVS and
  // then parse it in another func)
  if (!cJSON_PrintPreallocated(schedule, schedule_string,
                               CONFIG_ALIM_RESPONSE_BUFFER_SIZE, false)) {
    return_value = LOAD_JSON_TO_NVS_PARSING_FAILED;
    goto cleanup;
  }

  // open nvs session
  if (nvs_open("aridlink_sched", NVS_READWRITE, &handle) != ESP_OK) {
    return_value = LOAD_JSON_TO_NVS_WRITE_TO_NVS_FAILED;
    goto cleanup;
  }

  // mark nvs as opened so the cleanup stuff knows to close it
  nvs_opened = true;

  // get the old schedule version string from nvs
  if (nvs_get_str(handle, "sched_version", old_schedule_version,
                  &schedule_version_size) != ESP_OK) {
    return_value = LOAD_JSON_TO_NVS_WRITE_TO_NVS_FAILED;
    goto cleanup;
  }

  // write the new schedule version string to nvs
  if (nvs_set_str(handle, "sched_version", schedule_version) != ESP_OK) {
    return_value = LOAD_JSON_TO_NVS_WRITE_TO_NVS_FAILED;
  }

  // write the new schedule to nvs
  if (nvs_set_str(handle, "current_sched", schedule_string) != ESP_OK) {
    return_value = LOAD_JSON_TO_NVS_WRITE_TO_NVS_FAILED;
    goto cleanup;
  }

  // commit changes to nvs
  if (nvs_commit(handle) != ESP_OK) {
    return_value = LOAD_JSON_TO_NVS_WRITE_TO_NVS_FAILED;
    goto cleanup;
  }

  ESP_LOGI(TASK_TAG, "Checking if the schedule has changed...");
  ESP_LOGI(TASK_TAG, "Old schedule version string: %s", old_schedule_version);
  ESP_LOGI(TASK_TAG, "New schedule version string: %s", schedule_version);

  // check if the schedule changed, and if it did, set the flag so the scheduler
  // knows
  const int strcmp_value = strcmp(old_schedule_version, schedule_version);
  if (strcmp_value != 0) {
    ESP_LOGW(TASK_TAG, "A change has been detected in the schedule!");
    schedule_changed = true;
  } else {
    ESP_LOGI(TASK_TAG, "The schedule has not changed. Ignoring.");
  }

cleanup:
  if (nvs_opened) {
    nvs_close(handle);
  }

  // free up json stuff
  cJSON_free(schedule_version);
  cJSON_Delete(root);

  return return_value;
}