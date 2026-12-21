typedef enum {
  PROVISIONING_NVS_FAILURE,
  PROVISIONING_OK
} Provisioning_Status_T;

Provisioning_Status_T get_provisioning_state(bool *provisioned_state);