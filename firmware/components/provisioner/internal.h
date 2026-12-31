#ifndef ARIDLINK_PROVISIONER_INTERNAL_H
#define ARIDLINK_PROVISIONER_INTERNAL_H
#include "provisioner.h"

Provisioning_Status_T get_provisioning_state(bool *provisioned_state);

Keygen_Status_T check_whether_login_secret_exists(bool *login_secret_exists);

Keygen_Status_T generate_login_secret_and_store_in_nvs(void);

Keygen_Status_T retrieve_login_secret_from_nvs(char *login_secret);

Provisioning_Status_T generate_dar(DAR_t *dar);

int convert_dar_to_json(const DAR_t *dar, char *out_buf,
                        const size_t out_buf_size);

Provisioning_Status_T request_device_activation(const char *dar_json,
                                                const size_t dar_json_len);

#endif // ARIDLINK_PROVISIONER_INTERNAL_H