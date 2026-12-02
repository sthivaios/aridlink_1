#include "provisioner.h"

#include "esp_log.h"
#include "nvs.h"

static const char *TAG = "provisioner";

Provisioning_Status_T get_provisioning_state(bool *provisioned_state) {
  nvs_handle_t nvs_handle;
  bool nvs_opened = false;
  Provisioning_Status_T return_value = PROVISIONING_OK;

  const esp_err_t nvs_open_result = nvs_open("provisioning", NVS_READONLY, &nvs_handle);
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
  if (nvs_get_u8(nvs_handle, "device_is_provisioned", &provisioned_state_from_nvs) != ESP_OK) {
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