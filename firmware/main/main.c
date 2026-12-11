#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "control_state.h"
#include "driver/uart.h"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_sntp.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "radar.h"
#include "status_auth.h"

static const char *TAG = "SMART_LIGHT";
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static light_control_state control;

_Static_assert(sizeof(CONFIG_LIGHT_STATUS_TOKEN) <= 65,
               "Status bearer token must be 64 characters or fewer");

static uint64_t monotonic_ms(void)
{
    const int64_t elapsed_us = esp_timer_get_time();
    return elapsed_us > 0 ? (uint64_t)elapsed_us / 1000u : 0;
}

static void sensor_task(void *arg)
{
    (void)arg;
    radar_parser parser = {0};
    uint8_t buf[256];
    bool logged_valid = false;
    bool logged_present = false;

    for (;;) {
        const int n = uart_read_bytes(UART_NUM_1, buf, sizeof(buf), pdMS_TO_TICKS(20));
        const uint64_t now_ms = monotonic_ms();

        portENTER_CRITICAL(&lock);
        for (int i = 0; i < n; ++i) {
            uint8_t mode;
            if (radar_feed(&parser, buf[i], &mode)) {
                light_control_report(&control, mode, now_ms);
            }
        }
        light_control_tick(&control, now_ms);
        const bool valid = control.sensor_valid;
        const bool present = valid && control.reported_occupied;
        portEXIT_CRITICAL(&lock);

        if (valid != logged_valid || (valid && present != logged_present)) {
            ESP_LOGI(TAG, "Radar: %s", valid ? (present ? "occupied" : "clear") : "no valid reports");
            logged_valid = valid;
            logged_present = present;
        }
    }
}

static esp_err_t status_handler(httpd_req_t *req)
{
    char authorization[72];
    const size_t authorization_length =
        httpd_req_get_hdr_value_len(req, "Authorization");
    if (authorization_length == 0 || authorization_length >= sizeof(authorization) ||
        httpd_req_get_hdr_value_str(req, "Authorization", authorization,
                                    sizeof(authorization)) != ESP_OK ||
        !status_authorization_valid(authorization, CONFIG_LIGHT_STATUS_TOKEN)) {
        httpd_resp_set_status(req, "401 Unauthorized");
        httpd_resp_set_hdr(req, "WWW-Authenticate", "Bearer realm=\"status\"");
        return httpd_resp_sendstr(req, "Unauthorized");
    }

    light_control_state snapshot;
    portENTER_CRITICAL(&lock);
    snapshot = control;
    portEXIT_CRITICAL(&lock);

    char json[256];
    snprintf(json, sizeof(json),
             "{\"sensor_valid\":%s,\"presence\":%s,\"light_on\":%s,\"last_delivered\":%s}",
             snapshot.sensor_valid ? "true" : "false",
             snapshot.sensor_valid ? (snapshot.reported_occupied ? "true" : "false") : "null",
             snapshot.known ? (snapshot.desired_on ? "true" : "false") : "null",
             snapshot.delivered_known ? (snapshot.delivered_on ? "true" : "false") : "null");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
    return httpd_resp_sendstr(req, json);
}

static bool wait_for_system_clock(void)
{
    const esp_err_t err = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(10000));
    time_t now;
    time(&now);
    // Reject an unset clock; certificate validity dates must be checked.
    return err == ESP_OK && now >= (time_t)1704067200;
}

static uint32_t next_retry_delay(uint32_t current_ms)
{
    return current_ms >= 16000 ? 30000 : current_ms * 2;
}

static void delivery_task(void *arg)
{
    (void)arg;
    const char *url = CONFIG_LIGHT_WEBHOOK;
    bool retry_state_known = false;
    bool retry_state = false;
    bool clock_synced = false;
    uint32_t retry_delay_ms = 1000;
    uint64_t retry_at_ms = 0;

    for (;;) {
        light_control_state snapshot;
        portENTER_CRITICAL(&lock);
        snapshot = control;
        portEXIT_CRITICAL(&lock);

        bool desired_on = false;
        if (!snapshot.connected) {
            retry_state_known = false;
            retry_delay_ms = 1000;
            retry_at_ms = 0;
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        if (!light_control_delivery_pending(&snapshot, &desired_on)) {
            retry_state_known = false;
            retry_delay_ms = 1000;
            retry_at_ms = 0;
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        if (!retry_state_known || retry_state != desired_on) {
            retry_state_known = true;
            retry_state = desired_on;
            retry_delay_ms = 1000;
            retry_at_ms = 0;
        }

        if (monotonic_ms() < retry_at_ms) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        if (!clock_synced) {
            if (!wait_for_system_clock()) {
                ESP_LOGW(TAG, "System time is not synchronized; HTTPS delivery deferred");
                retry_at_ms = monotonic_ms() + retry_delay_ms;
                retry_delay_ms = next_retry_delay(retry_delay_ms);
                vTaskDelay(pdMS_TO_TICKS(1000));
                continue;
            }
            clock_synced = true;
        }

        const char *body = desired_on ? "{\"on\":true}" : "{\"on\":false}";
        esp_http_client_config_t cfg = {
            .url = url,
            .method = HTTP_METHOD_POST,
            .timeout_ms = 5000,
            .disable_auto_redirect = true,
            .crt_bundle_attach = esp_crt_bundle_attach,
        };
        esp_http_client_handle_t client = esp_http_client_init(&cfg);
        bool succeeded = false;
        int status = 0;
        if (client != NULL) {
            esp_http_client_set_header(client, "Content-Type", "application/json");
            esp_http_client_set_post_field(client, body, strlen(body));
            const esp_err_t err = esp_http_client_perform(client);
            status = esp_http_client_get_status_code(client);
            succeeded = err == ESP_OK && status >= 200 && status < 300;
            esp_http_client_cleanup(client);
        }

        if (succeeded) {
            portENTER_CRITICAL(&lock);
            light_control_record_delivery(&control, desired_on, true);
            portEXIT_CRITICAL(&lock);
            retry_state_known = false;
            retry_delay_ms = 1000;
            retry_at_ms = 0;
        } else {
            ESP_LOGW(TAG, "HTTPS webhook failed (HTTP %d); retrying with backoff", status);
            retry_at_ms = monotonic_ms() + retry_delay_ms;
            retry_delay_ms = next_retry_delay(retry_delay_ms);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
        portENTER_CRITICAL(&lock);
        light_control_set_connected(&control, false);
        portEXIT_CRITICAL(&lock);
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        portENTER_CRITICAL(&lock);
        light_control_set_connected(&control, true);
        portEXIT_CRITICAL(&lock);
        const ip_event_got_ip_t *event = data;
        ESP_LOGI(TAG, "Status: http://" IPSTR "/status (Bearer token required)",
                 IP2STR(&event->ip_info.ip));
    } else if (base == IP_EVENT && id == IP_EVENT_STA_LOST_IP) {
        portENTER_CRITICAL(&lock);
        light_control_set_connected(&control, false);
        portEXIT_CRITICAL(&lock);
        ESP_LOGW(TAG, "Lost IP address; reconnecting Wi-Fi");
        (void)esp_wifi_disconnect();
    }
}

static void connect_task(void *arg)
{
    (void)arg;
    for (;;) {
        portENTER_CRITICAL(&lock);
        const bool connected = control.connected;
        portEXIT_CRITICAL(&lock);

        wifi_ap_record_t ap;
        if (!connected && esp_wifi_sta_get_ap_info(&ap) != ESP_OK) {
            (void)esp_wifi_connect();
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

static void start_network(void)
{
    if (*CONFIG_LIGHT_WIFI_SSID == '\0') {
        ESP_LOGW(TAG, "No Wi-Fi configured; sensor only");
        return;
    }

    const size_t token_length = strlen(CONFIG_LIGHT_STATUS_TOKEN);
    if (token_length < 16 || token_length > 64) {
        ESP_LOGE(TAG, "Wi-Fi disabled: configure a 16-64 character status bearer token");
        return;
    }

    bool webhook_enabled = *CONFIG_LIGHT_WEBHOOK != '\0';
    if (webhook_enabled && strncmp(CONFIG_LIGHT_WEBHOOK, "https://", 8) != 0) {
        ESP_LOGE(TAG, "Webhook disabled: HTTPS is required for verified delivery");
        webhook_enabled = false;
    }

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    if (esp_netif_create_default_wifi_sta() == NULL) {
        abort();
    }
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_LOST_IP, wifi_event, NULL));

    if (webhook_enabled) {
        const esp_sntp_config_t sntp_config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
        ESP_ERROR_CHECK(esp_netif_sntp_init(&sntp_config));
    }

    wifi_config_t wifi = {0};
    _Static_assert(sizeof(CONFIG_LIGHT_WIFI_SSID) <= 33, "SSID must be at most 32 bytes");
    _Static_assert(sizeof(CONFIG_LIGHT_WIFI_PASSWORD) <= 65,
                   "Wi-Fi password must be at most 64 bytes");
    memcpy(wifi.sta.ssid, CONFIG_LIGHT_WIFI_SSID, strlen(CONFIG_LIGHT_WIFI_SSID));
    memcpy(wifi.sta.password, CONFIG_LIGHT_WIFI_PASSWORD, strlen(CONFIG_LIGHT_WIFI_PASSWORD));
    wifi.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi));
    ESP_ERROR_CHECK(esp_wifi_start());

    httpd_handle_t server = NULL;
    httpd_config_t server_config = HTTPD_DEFAULT_CONFIG();
    server_config.max_open_sockets = 4;
    server_config.lru_purge_enable = true;
    const httpd_uri_t route = {
        .uri = "/status",
        .method = HTTP_GET,
        .handler = status_handler,
    };
    ESP_ERROR_CHECK(httpd_start(&server, &server_config));
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &route));

    if (xTaskCreate(connect_task, "wifi_retry", 3072, NULL, 4, NULL) != pdPASS) {
        abort();
    }
    if (webhook_enabled &&
        xTaskCreate(delivery_task, "webhook", 8192, NULL, 4, NULL) != pdPASS) {
        abort();
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    const uart_config_t uart_config = {
        .baud_rate = 256000,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_1, 2048, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_NUM_1, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM_1, 4, 5, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    if (xTaskCreate(sensor_task, "sensor", 4096, NULL, 5, NULL) != pdPASS) {
        abort();
    }
    start_network();
}
