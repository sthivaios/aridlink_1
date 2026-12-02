idf_component_register(SRCS "lte.c"
                    INCLUDE_DIRS "include"
                    REQUIRES esp_modem
                    PRIV_REQUIRES esp_driver_gpio aridlink_common)
