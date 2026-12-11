// Adapted from Smart Lighting PCB Complete Report, section 7.7.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "radar.h"

static const char *TAG = "SMART_LIGHT";
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static struct { bool valid, present, known, desired, delivered_known, delivered, connected; } s;

static void sensor_task(void *arg)
{
    radar_parser parser = {0};
    uint8_t buf[256];
    bool known=false, occupied=false, desired=false;
    bool logged_valid=false, logged_present=false;
    TickType_t last_report=0, last_presence=0;
    for (;;) {
        int n = uart_read_bytes(UART_NUM_1,buf,sizeof(buf),pdMS_TO_TICKS(20));
        TickType_t now=xTaskGetTickCount();
        for (int i=0;i<n;i++) {
            uint8_t mode;
            if (radar_feed(&parser,buf[i],&mode)) {
                known=true; last_report=now; occupied=mode!=0;
                if (occupied) { desired=true; last_presence=now; }
            }
        }
        bool valid=known && now-last_report < pdMS_TO_TICKS(2000);
        if ((!valid || !occupied) && now-last_presence >= pdMS_TO_TICKS(30000)) desired=false;
        if (valid != logged_valid || (valid && occupied != logged_present)) {
            ESP_LOGI(TAG,"Radar: %s",valid?(occupied?"occupied":"clear"):"no valid reports");
            logged_valid=valid; logged_present=occupied;
        }
        portENTER_CRITICAL(&lock);
        s.valid=valid; s.present=valid && occupied; s.known=known; s.desired=desired;
        portEXIT_CRITICAL(&lock);
    }
}

static esp_err_t status_handler(httpd_req_t *req)
{
    char json[256];
    portENTER_CRITICAL(&lock);
    bool valid=s.valid, present=s.present, known=s.known, desired=s.desired;
    bool sent=s.delivered_known, delivered=s.delivered;
    portEXIT_CRITICAL(&lock);
    snprintf(json,sizeof(json),"{\"sensor_valid\":%s,\"presence\":%s,\"light_on\":%s,\"last_delivered\":%s}",
        valid?"true":"false",valid?(present?"true":"false"):"null",
        known?(desired?"true":"false"):"null",sent?(delivered?"true":"false"):"null");
    httpd_resp_set_type(req,"application/json");
    return httpd_resp_sendstr(req,json);
}

static void delivery_task(void *arg)
{
    const char *url=CONFIG_LIGHT_WEBHOOK;
    if (!*url) { vTaskDelete(NULL); return; }
    for (;;) {
        portENTER_CRITICAL(&lock);
        bool desired=s.desired;
        bool send=s.connected && s.known && (!s.delivered_known || s.delivered!=desired);
        portEXIT_CRITICAL(&lock);
        if (send) {
            const char *body=desired?"{\"on\":true}":"{\"on\":false}";
            esp_http_client_config_t cfg={.url=url,.method=HTTP_METHOD_POST,.timeout_ms=2500,.disable_auto_redirect=true};
            esp_http_client_handle_t h=esp_http_client_init(&cfg);
            if (h) {
                esp_http_client_set_header(h,"Content-Type","application/json");
                esp_http_client_set_post_field(h,body,strlen(body));
                esp_err_t err=esp_http_client_perform(h);
                int status=esp_http_client_get_status_code(h);
                esp_http_client_cleanup(h);
                if (err==ESP_OK && status>=200 && status<300) {
                    portENTER_CRITICAL(&lock);
                    s.delivered_known=true; s.delivered=desired;
                    portEXIT_CRITICAL(&lock);
                } else ESP_LOGW(TAG,"Light webhook failed (HTTP %d); will retry",status);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base==WIFI_EVENT && (id==WIFI_EVENT_STA_START || id==WIFI_EVENT_STA_DISCONNECTED)) {
        portENTER_CRITICAL(&lock); s.connected=false; portEXIT_CRITICAL(&lock);
    } else if (base==IP_EVENT && id==IP_EVENT_STA_GOT_IP) {
        portENTER_CRITICAL(&lock); s.connected=true; portEXIT_CRITICAL(&lock);
        ip_event_got_ip_t *event=data;
        ESP_LOGI(TAG,"Status: http://" IPSTR "/status",IP2STR(&event->ip_info.ip));
    }
}

static void connect_task(void *arg)
{
    for (;;) {
        portENTER_CRITICAL(&lock); bool connected=s.connected; portEXIT_CRITICAL(&lock);
        // An associated station may still be waiting for DHCP.
        wifi_ap_record_t ap;
        if (!connected && esp_wifi_sta_get_ap_info(&ap)!=ESP_OK) (void)esp_wifi_connect();
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

static void start_network(void)
{
    if (!*CONFIG_LIGHT_WIFI_SSID) { ESP_LOGW(TAG,"No Wi-Fi configured; sensor only"); return; }
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    if (!esp_netif_create_default_wifi_sta()) abort();
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,wifi_event,NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,wifi_event,NULL));
    wifi_config_t wifi={0};
    _Static_assert(sizeof(CONFIG_LIGHT_WIFI_SSID)<=33,"SSID must be at most 32 bytes");
    _Static_assert(sizeof(CONFIG_LIGHT_WIFI_PASSWORD)<=65,"Wi-Fi password must be at most 64 bytes");
    memcpy(wifi.sta.ssid,CONFIG_LIGHT_WIFI_SSID,strlen(CONFIG_LIGHT_WIFI_SSID));
    memcpy(wifi.sta.password,CONFIG_LIGHT_WIFI_PASSWORD,strlen(CONFIG_LIGHT_WIFI_PASSWORD));
    wifi.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA,&wifi));
    ESP_ERROR_CHECK(esp_wifi_start());
    httpd_handle_t server=NULL;
    httpd_config_t cfg=HTTPD_DEFAULT_CONFIG();
    httpd_uri_t route={.uri="/status",.method=HTTP_GET,.handler=status_handler};
    ESP_ERROR_CHECK(httpd_start(&server,&cfg));
    ESP_ERROR_CHECK(httpd_register_uri_handler(server,&route));
    if (xTaskCreate(connect_task,"wifi_retry",3072,NULL,4,NULL)!=pdPASS ||
        xTaskCreate(delivery_task,"webhook",6144,NULL,4,NULL)!=pdPASS) abort();
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    const uart_config_t cfg={.baud_rate=256000,.data_bits=UART_DATA_8_BITS,
        .parity=UART_PARITY_DISABLE,.stop_bits=UART_STOP_BITS_1,
        .flow_ctrl=UART_HW_FLOWCTRL_DISABLE,.source_clk=UART_SCLK_DEFAULT};
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_1,2048,0,0,NULL,0));
    ESP_ERROR_CHECK(uart_param_config(UART_NUM_1,&cfg));
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM_1,4,5,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE));
    if (xTaskCreate(sensor_task,"sensor",4096,NULL,5,NULL)!=pdPASS) abort();
    start_network();
}
