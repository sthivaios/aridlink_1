#ifndef ARIDLINK_PROVISIONER_H
#define ARIDLINK_PROVISIONER_H

typedef enum {
  PROVISIONING_NVS_FAILURE,
  PROVISIONING_OK
} Provisioning_Status_T;

Provisioning_Status_T get_provisioning_state(bool *provisioned_state);

Provisioning_Status_T generate_login_secret_and_store_in_nvs(void);
Keygen_Status_T generate_login_secret_and_store_in_nvs(void);

Keygen_Status_T retrieve_login_secret_from_nvs(char *login_secret);

#endif // ARIDLINK_PROVISIONER_H
