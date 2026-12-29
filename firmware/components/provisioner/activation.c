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

#include "esp_crt_bundle.h"
#include "esp_err.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "lte.h"
#include "provisioner.h"
#include "internal.h"

#include <sdkconfig.h>

static const char *TAG = "provisioner_activation";

Provisioning_Status_T generate_dar(DAR_t *dar) {
  // cleanup values (see cleanup label)
  Provisioning_Status_T return_value = PROVISIONING_OK;

  // login secret buffer
  char login_secret[CONFIG_LOGIN_SECRET_LENGTH * 2 + 1];

  // get login secret
  if (retrieve_login_secret_from_nvs(login_secret) != KEYGEN_OK) {
    ESP_LOGE(TAG, "DAR generation failed! Could not retrieve login secret "
                  "from NVS");
    return_value = PROVISIONING_NVS_FAILURE;
    goto cleanup;
  }

  char imei[STANDARD_IMEI_LENGTH_W_NULTERM] = {0};
  const size_t imei_len = get_imei(imei, sizeof(imei));

  if (imei_len != STANDARD_IMEI_LENGTH) {
    ESP_LOGE(TAG, "DAR generation failed! The modem's IMEI length seems "
                  "abnormal");
    return_value = PROVISIONING_MODEM_ISSUE;
    goto cleanup;
  }

  snprintf(dar->activation_code, sizeof(dar->activation_code), "%s",
           CONFIG_DEVELOPMENT_DEVICE_ACTIVATION_CODE);
  memcpy(dar->imei, imei, sizeof(dar->imei));
  snprintf(dar->login_secret, sizeof(dar->login_secret), "%s", login_secret);

cleanup:
  // return the return value
  return return_value;
}

int convert_dar_to_json(const DAR_t *dar, char *out_buf,
                               const size_t out_buf_size) {
  if (!out_buf || out_buf_size == 0) {
    return -1;
  }

  return snprintf(out_buf, out_buf_size,
                  "{\"activationCode\":\"%s\","
                  "\"imei\":\"%s\",\"secretKey\":\"%s\"}",
                  dar->activation_code, dar->imei, dar->login_secret);
}

Provisioning_Status_T request_device_activation(const char *dar_json,
                                                const size_t dar_json_len) {
  if (!dar_json || dar_json_len == 0) {
    return PROVISIONING_INVALID_ARGUMENT;
  }

  // the esp_http_client configuration
  const esp_http_client_config_t config = {
      .url = "https://" CONFIG_ALIM_DEVELOPMENT_HOSTNAME "/api/activate",
      .method = HTTP_METHOD_POST,
      .timeout_ms = 10000,
      .crt_bundle_attach = esp_crt_bundle_attach};

  // init the client and the handle
  const esp_http_client_handle_t client = esp_http_client_init(&config);
  if (!client)
    return PROVISIONING_HTTP_FAILURE;

  Provisioning_Status_T result = PROVISIONING_HTTP_FAILURE;

  // open the client
  const esp_err_t err = esp_http_client_open(client, dar_json_len);

  // check if it errored
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "http client open failed: %s", esp_err_to_name(err));
    goto cleanup;
  }

  const int written = esp_http_client_write(client, dar_json, dar_json_len);

  if (written < 0 || (size_t)written != dar_json_len) {
    ESP_LOGE(TAG, "Failed to write DAR request");
    goto cleanup;
  }

  // read response headers and status code
  const int64_t content_length = esp_http_client_fetch_headers(client);
  if (content_length < 0) {
    ESP_LOGE(TAG, "Failed to fetch HTTP response headers");
    goto cleanup;
  }

  const int status_code = esp_http_client_get_status_code(client);

  // log whether it worked and return OK or FAIL
  switch (status_code) {
  case 200:
    ESP_LOGI(TAG, "Device activation successful!");
    result = PROVISIONING_OK;
    break;
  case 400:
    ESP_LOGE(TAG,
             "DEVICE ACTIVATION FAILURE: Malformed Device Activation Request");
    result = PROVISIONING_MALFORMED_DAR;
    break;
  case 401:
    ESP_LOGE(TAG, "DEVICE ACTIVATION FAILURE: Unauthorized/Invalid "
                  "activation credentials");
    result = PROVISIONING_UNAUTHORIZED;
    break;
  case 403:
    ESP_LOGE(TAG, "DEVICE ACTIVATION FAILURE: Activation attempt "
                  "triggered an ALIM security violation");
    result = PROVISIONING_ALIM_SECURITY_VIOLATION;
    break;
  default:
    if (status_code >= 500 && status_code <= 599) {
      ESP_LOGE(TAG, "DEVICE ACTIVATION FAILURE: Unhandled ALIM exception");
      result = PROVISIONING_UNHANDLED_ALIM_EXCEPTION;
      break;
    }
    ESP_LOGE(TAG, "DEVICE ACTIVATION FAILURE: Unhandled API call failure");
    result = PROVISIONING_UNHANDLED_API_CALL_FAILURE;
    break;
  }

cleanup:
  esp_http_client_close(client);
  esp_http_client_cleanup(client);
  return result;
}