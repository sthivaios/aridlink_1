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
#include "esp_log.h"
#include "esp_random.h"
#include "include/provisioner.h"
#include "internal.h"
#include "nvs.h"

static const char *TAG = "provisioner_key_generation";

Keygen_Status_T check_whether_login_secret_exists(bool *login_secret_exists) {
  // cleanup values (see cleanup label)
  Keygen_Status_T return_value = KEYGEN_OK;
  bool nvs_opened = false;

  *login_secret_exists = false;
  size_t login_secret_size = CONFIG_LOGIN_SECRET_LENGTH * 2 + 1;

  // create a new nvs handle
  nvs_handle_t nvs_handle;

  // attempt to open nvs session
  const esp_err_t nvs_open_result =
      nvs_open("provisioner", NVS_READONLY, &nvs_handle);
  if (nvs_open_result == ESP_ERR_NVS_NOT_FOUND) {
    goto cleanup;
  }
  if (nvs_open_result != ESP_OK) {
    return_value = KEYGEN_NVS_FAILURE;
    goto cleanup;
  }
  nvs_opened = true; // mark nvs as opened so cleanup knows to close it

  // attempt to get the login secret
  const esp_err_t nvs_get_result =
      nvs_get_str(nvs_handle, "login_secret", NULL, &login_secret_size);
  if (nvs_get_result == ESP_ERR_NVS_NOT_FOUND) {
    goto cleanup;
  }
  if (nvs_get_result != ESP_OK) {
    return_value = KEYGEN_NVS_FAILURE;
    goto cleanup;
  }

  if (login_secret_size != CONFIG_LOGIN_SECRET_LENGTH * 2 + 1) {
    ESP_LOGE(TAG, "Login secret size mismatch. Will treat as invalid.");
    return_value = KEYGEN_OK;
  } else {
    *login_secret_exists = true;
  }

cleanup:
  // close nvs if it was opened
  if (nvs_opened) {
    nvs_close(nvs_handle);
  }
  // return the return value
  return return_value;
}

Keygen_Status_T generate_login_secret_and_store_in_nvs(void) {
  // cleanup values (see cleanup label)
  Provisioning_Status_T return_value = KEYGEN_OK;
  bool nvs_opened = false;

  // login secret buffer
  // this is double the configured size since that is in bytes, plus one more
  // for the null terminator
  char login_secret[CONFIG_LOGIN_SECRET_LENGTH * 2 + 1];

  // generate random secret
  random_hex_generator(login_secret, 64);

  // create a new nvs handle
  nvs_handle_t nvs_handle;

  // attempt to open nvs session
  if (nvs_open("provisioner", NVS_READWRITE, &nvs_handle) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to open NVS");
    return_value = KEYGEN_NVS_FAILURE;
    goto cleanup;
  }
  nvs_opened = true; // mark nvs as opened so cleanup knows to close it

  // attempt to store the new login secret
  if (nvs_set_str(nvs_handle, "login_secret", login_secret) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to set new login secret in NVS");
    return_value = KEYGEN_NVS_FAILURE;
    goto cleanup;
  }

  // commit changes to nvs
  if (nvs_commit(nvs_handle) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to commit NVS");
    return_value = KEYGEN_NVS_FAILURE;
    goto cleanup;
  }

cleanup:
  // close nvs if it was opened
  if (nvs_opened) {
    nvs_close(nvs_handle);
  }

  // return the return value
  return return_value;
}

Keygen_Status_T retrieve_login_secret_from_nvs(char *login_secret) {
  // cleanup values (see cleanup label)
  Provisioning_Status_T return_value = KEYGEN_OK;
  bool nvs_opened = false;

  // login secret buffer
  // this is double the configured size since that is in bytes, plus one more
  // for the null terminator
  size_t login_secret_size = CONFIG_LOGIN_SECRET_LENGTH * 2 + 1;

  // create a new nvs handle
  nvs_handle_t nvs_handle;

  // attempt to open nvs session
  if (nvs_open("provisioner", NVS_READWRITE, &nvs_handle) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to open NVS");
    return_value = KEYGEN_NVS_FAILURE;
    goto cleanup;
  }
  nvs_opened = true; // mark nvs as opened so cleanup knows to close it

  // attempt to get the login secret
  if (nvs_get_str(nvs_handle, "login_secret", login_secret,
                  &login_secret_size) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to set new login secret in NVS");
    return_value = KEYGEN_NVS_FAILURE;
    goto cleanup;
  }

cleanup:
  // close nvs if it was opened
  if (nvs_opened) {
    nvs_close(nvs_handle);
  }

  // return the return value
  return return_value;
}

