idf_component_register(
    SRCS
        "app_main.c"
        "camera_service.c"
        "wifi_softap.c"
        "mjp1.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES
        esp_wifi
        esp_event
        esp_netif
        nvs_flash
        esp_timer
        esp_psram
        lwip
)
