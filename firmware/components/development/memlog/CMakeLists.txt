set(srcs "")
if(CONFIG_MEMLOG_TASK_ENABLED)
    list(APPEND srcs "memlog.c")
endif()

idf_component_register(SRCS ${srcs}
        INCLUDE_DIRS "include"
        PRIV_REQUIRES esp_driver_uart heap)