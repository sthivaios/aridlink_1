idf_component_register(SRCS "provisioner.c" "keygen.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES nvs_flash bootloader_support aridlink_common lte)
