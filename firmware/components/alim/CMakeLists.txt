idf_component_register(SRCS "alim.c" "fetch_task.c"
                    INCLUDE_DIRS "include"
                    PRIV_REQUIRES esp_http_client esp-tls aridlink_common lte scheduler esp_netif)
