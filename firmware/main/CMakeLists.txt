set(srcs
        "main.c"
        "fetch_task.c"
)

if(CONFIG_MEMLOG_TASK_ENABLED)
    list(APPEND srcs "memlog.c")
endif()

idf_component_register(SRCS ${srcs}
        INCLUDE_DIRS ".")