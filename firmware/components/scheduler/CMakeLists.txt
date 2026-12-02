idf_component_register(SRCS "scheduler.c" "scheduler_store.c" "scheduler_parse.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES freertos esp_driver_gpio valve_control nvs_flash espressif__cjson)