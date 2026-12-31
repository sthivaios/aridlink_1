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

#include "internal.h"

#include "esp_log.h"
#include "lte.h"
#include "nvs.h"

static const char *TAG = "provisioner";

Provisioning_Status_T get_provisioning_state(bool *provisioned_state) {
  nvs_handle_t nvs_handle;
  bool nvs_opened = false;
  Provisioning_Status_T return_value = PROVISIONING_OK;

  const esp_err_t nvs_open_result =
      nvs_open("provisioning", NVS_READONLY, &nvs_handle);
  if (nvs_open_result == ESP_ERR_NVS_NOT_FOUND) {
    ESP_LOGW(TAG, "This device has never been provisioned.");
    return_value = PROVISIONING_OK;
    *provisioned_state = false;
    goto cleanup;
  }
  if (nvs_open_result != ESP_OK) {
    ESP_LOGE(TAG, "Failed to open NVS session.");
    return_value = PROVISIONING_NVS_FAILURE;
    *provisioned_state = false;
    goto cleanup;
  }
  nvs_opened = true;

  uint8_t provisioned_state_from_nvs;
  const esp_err_t result = nvs_get_u8(nvs_handle, "provisioned",
                                      &provisioned_state_from_nvs);
  if (result == ESP_ERR_NVS_NOT_FOUND) {
    provisioned_state_from_nvs = 0;
  } else if (result != ESP_OK) {
    ESP_LOGE(TAG, "Failed to get value from NVS session.");
    return_value = PROVISIONING_NVS_FAILURE;
    *provisioned_state = false;
    goto cleanup;
  }

  if (provisioned_state_from_nvs != 0) {
    *provisioned_state = true;
  } else {
    *provisioned_state = false;
  }

cleanup:
  if (nvs_opened) {
    nvs_close(nvs_handle);
  }
  return return_value;
}

static Provisioning_Status_T set_provisioning_state(bool
  new_provisioned_state) {
  nvs_handle_t nvs_handle;
  bool nvs_opened = false;
  Provisioning_Status_T return_value = PROVISIONING_OK;

  const esp_err_t nvs_open_result =
      nvs_open("provisioning", NVS_READWRITE, &nvs_handle);
  if (nvs_open_result != ESP_OK) {
    ESP_LOGE(TAG, "Failed to write provisioning state (NVS ERROR)");
    return_value = PROVISIONING_NVS_FAILURE;
    goto cleanup;
  }
  nvs_opened = true;

  if (nvs_set_u8(nvs_handle, "provisioned", new_provisioned_state) !=
      ESP_OK) {
    ESP_LOGE(TAG, "Failed to write provisioning state (NVS ERROR)");
    return_value = PROVISIONING_NVS_FAILURE;
    goto cleanup;
  }

  if (nvs_commit(nvs_handle) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to write provisioning state (NVS ERROR)");
    return_value = PROVISIONING_NVS_FAILURE;
  }

cleanup:
  if (nvs_opened) {
    nvs_close(nvs_handle);
  }
  return return_value;
}

Provisioning_Status_T provision_device(void) {

  // check if the device is provisioned
  ESP_LOGI(TAG, "Checking provisioning state...");
  bool provisioning_state = false;
  if (get_provisioning_state(&provisioning_state) != PROVISIONING_OK) {
    return PROVISIONING_NVS_FAILURE;
  }
  if (provisioning_state) {
    return PROVISIONING_ALREADY_PROVISIONED;
  }

  // if it's not provisioned, generate a login secret
  bool login_secret_exists = false;
  if (check_whether_login_secret_exists(&login_secret_exists) != KEYGEN_OK) {
    return PROVISIONING_NVS_FAILURE;
  }

  if (!login_secret_exists) {
    if (generate_login_secret_and_store_in_nvs() != KEYGEN_OK) {
      return PROVISIONING_NVS_FAILURE;
    }
  }

  // wake the modem up
  modem_wakeup_or_sleep(true);

  // connect to lte
  if (lte_connect() != LTE_CONNECTED_SUCCESSFULLY) {
    return PROVISIONING_MODEM_ISSUE;
  }

  // generate device activation request
  ESP_LOGI(TAG, "Generating device activation request (DAR)...");
  DAR_t dar = {0};
  const Provisioning_Status_T dar_result = generate_dar(&dar);
  if (dar_result != PROVISIONING_OK) {
    return dar_result;
  }

  // convert dar struct to json string
  char dar_json[512] = {0};
  const int dar_to_json_result =
      convert_dar_to_json(&dar, dar_json, sizeof(dar_json));
  if (dar_to_json_result <= 0 || dar_to_json_result >= (int)sizeof(dar_json)) {
    ESP_LOGE(TAG, "Failed to convert DAR to JSON");
    return PROVISIONING_INVALID_ARGUMENT;
  }

  // submit device activation request
  ESP_LOGI(TAG, "Submitting device activation request to the AridLink "
                "Irrigation Manager...");
  const Provisioning_Status_T dar_submission_status =
      request_device_activation(dar_json, (size_t)dar_to_json_result);
  if (dar_submission_status != PROVISIONING_OK) {
    return dar_submission_status;
  }

  if (set_provisioning_state(true) != PROVISIONING_OK) {
    return PROVISIONING_NVS_FAILURE;
  }
  return PROVISIONING_OK;
}