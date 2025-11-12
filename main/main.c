#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_http_client.h"
#include "esp_timer.h"

// WiFi配置 - 请修改为你的WiFi信息
#define WIFI_SSID      "yao"
#define WIFI_PASSWORD  "20170402"

// HTTP请求配置
// #define HTTP_URL       "https://open.feishu.cn/anycross/trigger/callback/MGY2NTlmYjVlNjE1OGMzZmMzMDcxNmZlOWYxMjQyMTMy"  // 测试URL，可修改为你的服务器地址
#define HTTP_URL       "http://192.168.137.1:8080/api/v1/health"  // 测试URL，可修改为你的服务器地址
#define HTTP_TIMEOUT_MS 5000  // HTTP请求超时时间（毫秒）

// 定时器配置
#define HTTP_INTERVAL_SEC 30  // HTTP请求间隔（秒）

static const char *TAG = "WIFI_HTTP";

/* FreeRTOS事件组用于同步WiFi连接状态 */
static EventGroupHandle_t s_wifi_event_group;

/* WiFi事件位定义 */
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static int s_retry_num = 0;

/* WiFi最大重连次数 */
#define MAX_RETRY 5

/* WiFi事件处理函数 */
static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < MAX_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "重试连接WiFi (%d/%d)", s_retry_num, MAX_RETRY);
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
        ESP_LOGI(TAG, "WiFi连接失败");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "获得IP地址:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

/* HTTP事件处理函数 */
esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch(evt->event_id) {
        case HTTP_EVENT_ERROR:
            ESP_LOGE(TAG, "HTTP_EVENT_ERROR");
            if (evt->client) {
                esp_err_t err = esp_http_client_get_errno(evt->client);
                ESP_LOGE(TAG, "HTTP错误码: %d (%s)", err, esp_err_to_name(err));
            }
            break;
        case HTTP_EVENT_ON_CONNECTED:
            ESP_LOGI(TAG, "HTTP_EVENT_ON_CONNECTED - 已连接到服务器");
            break;
        case HTTP_EVENT_HEADER_SENT:
            ESP_LOGI(TAG, "HTTP_EVENT_HEADER_SENT - HTTP请求头已发送");
            break;
        case HTTP_EVENT_ON_HEADER:
            ESP_LOGI(TAG, "HTTP响应头: %s = %s", evt->header_key, evt->header_value);
            break;
        case HTTP_EVENT_ON_DATA:
            if (!esp_http_client_is_chunked_response(evt->client)) {
                ESP_LOGI(TAG, "HTTP响应数据长度: %d 字节", evt->data_len);
                if (evt->data_len > 0 && evt->data_len < 512) {
                    ESP_LOGI(TAG, "HTTP响应内容: %.*s", evt->data_len, (char*)evt->data);
                } else if (evt->data_len > 0) {
                    ESP_LOGI(TAG, "HTTP响应内容（前256字节）: %.*s", 256, (char*)evt->data);
                }
            } else {
                ESP_LOGI(TAG, "HTTP分块响应数据长度: %d 字节", evt->data_len);
            }
            break;
        case HTTP_EVENT_ON_FINISH:
            ESP_LOGI(TAG, "HTTP_EVENT_ON_FINISH - HTTP请求完成");
            break;
        case HTTP_EVENT_DISCONNECTED:
            ESP_LOGI(TAG, "HTTP_EVENT_DISCONNECTED - 已断开连接");
            break;
        default:
            break;
    }
    return ESP_OK;
}

/* 执行HTTP GET请求 */
static void perform_http_request(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "开始发送HTTP请求到: %s", HTTP_URL);
    ESP_LOGI(TAG, "超时时间: %d 毫秒", HTTP_TIMEOUT_MS);
    
    esp_http_client_config_t config = {
        .url = HTTP_URL,
        .event_handler = http_event_handler,
        .timeout_ms = HTTP_TIMEOUT_MS,
        .skip_cert_common_name_check = false,  // HTTP不需要证书检查
        .keep_alive_enable = true,              // 启用HTTP Keep-Alive
        .keep_alive_idle = 5,                   // Keep-Alive空闲时间（秒）
        .keep_alive_interval = 5,               // Keep-Alive探测间隔（秒）
        .keep_alive_count = 3,                  // Keep-Alive探测次数
    };
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    
    if (client == NULL) {
        ESP_LOGE(TAG, "HTTP客户端初始化失败！");
        return;
    }
    
    // 设置HTTP请求方法为GET（默认就是GET，这里显式设置）
    esp_http_client_set_method(client, HTTP_METHOD_GET);
    
    // 设置User-Agent（某些服务器可能需要）
    esp_http_client_set_header(client, "User-Agent", "ESP32-HTTP-Client/1.0");
    
    ESP_LOGI(TAG, "HTTP客户端已初始化，开始执行请求...");
    
    esp_err_t err = esp_http_client_perform(client);
    
    if (err == ESP_OK) {
        int status_code = esp_http_client_get_status_code(client);
        int64_t content_length = esp_http_client_get_content_length(client);
        ESP_LOGI(TAG, "========================================");
        ESP_LOGI(TAG, "✓ HTTP请求成功！");
        ESP_LOGI(TAG, "状态码: %d", status_code);
        ESP_LOGI(TAG, "内容长度: %lld 字节", content_length);
        ESP_LOGI(TAG, "========================================");
    } else {
        ESP_LOGE(TAG, "========================================");
        ESP_LOGE(TAG, "✗ HTTP请求失败！");
        ESP_LOGE(TAG, "错误代码: %s (%d)", esp_err_to_name(err), err);
        
        // 获取更详细的错误信息
        int status_code = esp_http_client_get_status_code(client);
        if (status_code > 0) {
            ESP_LOGE(TAG, "HTTP状态码: %d", status_code);
        }
        
        // 检查常见的错误类型
        if (err == ESP_ERR_HTTP_CONNECT) {
            ESP_LOGE(TAG, "错误类型: 连接失败");
            ESP_LOGE(TAG, "可能原因: 服务器不可达、端口错误、防火墙阻止");
        } else if (err == ESP_ERR_HTTP_TIMEOUT) {
            ESP_LOGE(TAG, "错误类型: 请求超时");
            ESP_LOGE(TAG, "建议: 增加超时时间或检查网络连接");
        } else if (err == ESP_ERR_HTTP_WRITE_DATA) {
            ESP_LOGE(TAG, "错误类型: 写入数据失败");
        } else if (err == ESP_ERR_HTTP_FETCH_HEADER) {
            ESP_LOGE(TAG, "错误类型: 获取响应头失败");
        }
        
        ESP_LOGE(TAG, "========================================");
    }
    
    esp_http_client_cleanup(client);
}

/* 定时器回调函数 */
void http_timer_callback(void* arg)
{
    // 检查WiFi是否已连接
    EventBits_t bits = xEventGroupGetBits(s_wifi_event_group);
    if (bits & WIFI_CONNECTED_BIT) {
        perform_http_request();
    } else {
        ESP_LOGW(TAG, "WiFi未连接，跳过HTTP请求");
    }
}

/* WiFi初始化 */
static void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "WiFi初始化完成，正在连接SSID: %s", WIFI_SSID);
}

/* 主函数 */
void app_main(void)
{
    // 初始化NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 初始化WiFi
    wifi_init_sta();

    // 等待WiFi连接
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "WiFi连接成功！");
        
        // 创建定时器，每HTTP_INTERVAL_SEC秒执行一次HTTP请求
        const esp_timer_create_args_t timer_args = {
            .callback = &http_timer_callback,
            .name = "http_timer"
        };
        esp_timer_handle_t http_timer;
        ESP_ERROR_CHECK(esp_timer_create(&timer_args, &http_timer));
        ESP_ERROR_CHECK(esp_timer_start_periodic(http_timer, HTTP_INTERVAL_SEC * 1000000));
        
        ESP_LOGI(TAG, "定时器已启动，每 %d 秒发送一次HTTP请求", HTTP_INTERVAL_SEC);
        
        // 立即执行一次HTTP请求
        perform_http_request();
        
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGI(TAG, "WiFi连接失败，已达到最大重试次数");
    } else {
        ESP_LOGE(TAG, "未知事件");
    }
}

