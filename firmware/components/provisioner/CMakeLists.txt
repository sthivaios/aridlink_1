idf_component_register(SRCS "provisioner.c" "keygen.c" "activation.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES nvs_flash bootloader_support aridlink_common lte esp_http_client esp-tls)
