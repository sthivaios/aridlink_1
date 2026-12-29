#ifndef ARIDLINK_PROVISIONER_H
#define ARIDLINK_PROVISIONER_H
#include "aridlink_common.h"

#include <sdkconfig.h>

typedef enum { KEYGEN_NVS_FAILURE, KEYGEN_OK } Keygen_Status_T;

typedef enum {
  PROVISIONING_NVS_FAILURE,
  PROVISIONING_MODEM_ISSUE,
  PROVISIONING_HTTP_FAILURE,
  PROVISIONING_MALFORMED_DAR,
  PROVISIONING_ALIM_SECURITY_VIOLATION,
  PROVISIONING_UNAUTHORIZED,
  PROVISIONING_UNHANDLED_ALIM_EXCEPTION,
  PROVISIONING_UNHANDLED_API_CALL_FAILURE,
  PROVISIONING_INVALID_ARGUMENT,
  PROVISIONING_OK
} Provisioning_Status_T;

typedef struct {
  char activation_code[CONFIG_LOGIN_SECRET_LENGTH * 2 + 1];
  char imei[STANDARD_IMEI_LENGTH_W_NULTERM];
  char login_secret[CONFIG_LOGIN_SECRET_LENGTH * 2 + 1];
} DAR_t;

Provisioning_Status_T get_provisioning_state(bool *provisioned_state);

Keygen_Status_T generate_login_secret_and_store_in_nvs(void);

Keygen_Status_T retrieve_login_secret_from_nvs(char *login_secret);

Provisioning_Status_T generate_dar(DAR_t *dar);

int convert_dar_to_json(const DAR_t *dar, char *out_buf,
                        const size_t out_buf_size);

Provisioning_Status_T request_device_activation(const char *dar_json,
                                                const size_t dar_json_len);

#endif // ARIDLINK_PROVISIONER_H
