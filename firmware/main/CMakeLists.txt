idf_component_register(SRCS "main.c" "radar.c" INCLUDE_DIRS "." PRIV_REQUIRES esp_driver_uart esp_http_client esp_http_server esp_wifi esp_event esp_netif nvs_flash)
