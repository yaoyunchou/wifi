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

// WiFi配置 - 支持多个WiFi网络，如果第一个连不上会自动尝试第二个
#define WIFI_NETWORK_COUNT 2  // WiFi网络数量

// WiFi网络配置结构体
typedef struct {
    const char* ssid;
    const char* password;
} wifi_network_t;

// WiFi网络配置数组（按优先级排序，第一个优先连接）
static const wifi_network_t wifi_networks[WIFI_NETWORK_COUNT] = {
    {"yao", "20170402"},           // 第一个WiFi（优先）
    {"cheng", "20170402"},  // 第二个WiFi（备用，请修改为实际的WiFi名称和密码）
};
// 设备：
//  6bbff168-631d-48f5-b8d7-3ab6d7808785 测试
//  9159e4a3-0eca-45e2-a52b-a442c0050241 看家
// HTTP请求配置
// #define HTTP_URL       "https://open.feishu.cn/anycross/trigger/callback/MGY2NTlmYjVlNjE1OGMzZmMzMDcxNmZlOWYxMjQyMTMy"  // 测试URL，可修改为你的服务器地址
// #define HTTP_URL       "https://nestapi.xfysj.top/xcx/api/v1/esp32/health/6bbff168-631d-48f5-b8d7-3ab6d7808785"  // 测试URL，可修改为你的服务器地址
#define HTTP_URL       "http://192.168.137.1:8080/api/v1/esp32/health/6bbff168-631d-48f5-b8d7-3ab6d7808785"  // 测试URL，可修改为你的服务器地址
#define HTTP_TIMEOUT_MS 5000  // HTTP请求超时时间（毫秒）
// 6bbff168-631d-48f5-b8d7-3ab6d7808785
// 定时器配置
#define HTTP_INTERVAL_SEC 30  // HTTP请求间隔（秒）

// 功耗监控配置
#define POWER_MONITOR_INTERVAL_SEC 60  // 功耗统计输出间隔（秒）

static const char *TAG = "WIFI_HTTP";

// ==================== 功耗统计相关 ====================

/* ESP32-C3 典型功耗数据（毫安，基于3.3V供电）
 * 注意：实际功耗会因硬件、信号强度、环境等因素而有所不同
 */
#define POWER_WIFI_IDLE_MA        65   // WiFi连接但空闲时的功耗（mA）
#define POWER_WIFI_TX_MA          100  // WiFi发送数据时的功耗（mA）
#define POWER_HTTP_REQUEST_MA     100  // HTTP请求时的功耗（mA）
#define POWER_CPU_IDLE_MA         20   // CPU空闲时的功耗（mA）
#define POWER_DEEP_SLEEP_UA       100  // 深度睡眠时的功耗（μA，未使用）

// 功耗统计结构体
typedef struct {
    uint64_t wifi_idle_time_us;      // WiFi空闲时间（微秒）
    uint64_t http_request_time_us;   // HTTP请求时间（微秒）
    uint64_t total_time_us;          // 总运行时间（微秒）
    uint64_t start_time_us;          // 启动时间（微秒）
} power_stats_t;

static power_stats_t s_power_stats = {0};

/* FreeRTOS事件组用于同步WiFi连接状态 */
static EventGroupHandle_t s_wifi_event_group;

/* WiFi事件位定义 */
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static int s_retry_num = 0;              // 当前WiFi的重试次数
static int s_current_wifi_index = 0;     // 当前尝试的WiFi索引（0表示第一个）

/* WiFi最大重连次数 */
#define MAX_RETRY 5  // 每个WiFi网络最多重试5次

/* WiFi事件处理函数 */
static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        // WiFi启动后，尝试连接第一个网络
        s_current_wifi_index = 0;
        s_retry_num = 0;
        ESP_LOGI(TAG, "开始连接WiFi [%s]...", wifi_networks[s_current_wifi_index].ssid);
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t* disconnected = (wifi_event_sta_disconnected_t*) event_data;
        ESP_LOGI(TAG, "WiFi断开连接 [%s]，原因: %d", 
                 wifi_networks[s_current_wifi_index].ssid, disconnected->reason);
        
        if (s_retry_num < MAX_RETRY) {
            // 重试当前WiFi
            vTaskDelay(pdMS_TO_TICKS(1000));  // 等待1秒再重试
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "重试连接WiFi [%s] (%d/%d)", 
                     wifi_networks[s_current_wifi_index].ssid, s_retry_num, MAX_RETRY);
        } else {
            // 当前WiFi重试失败，尝试下一个WiFi
            s_current_wifi_index++;
            if (s_current_wifi_index < WIFI_NETWORK_COUNT) {
                // 先断开当前连接
                esp_wifi_disconnect();
                vTaskDelay(pdMS_TO_TICKS(100));  // 等待100ms确保断开完成
                
                // 切换到下一个WiFi
                wifi_config_t wifi_config = {
                    .sta = {
                        .ssid = "",
                        .password = "",
                        .threshold.authmode = WIFI_AUTH_WPA2_PSK,
                    },
                };
                strncpy((char*)wifi_config.sta.ssid, wifi_networks[s_current_wifi_index].ssid, 
                        sizeof(wifi_config.sta.ssid) - 1);
                strncpy((char*)wifi_config.sta.password, wifi_networks[s_current_wifi_index].password, 
                        sizeof(wifi_config.sta.password) - 1);
                
                ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
                s_retry_num = 0;
                ESP_LOGI(TAG, "WiFi [%s] 连接失败，切换到WiFi [%s]，开始连接...", 
                         wifi_networks[s_current_wifi_index - 1].ssid,
                         wifi_networks[s_current_wifi_index].ssid);
                vTaskDelay(pdMS_TO_TICKS(500));  // 等待500ms再连接
                esp_wifi_connect();
            } else {
                // 所有WiFi都尝试失败
                ESP_LOGE(TAG, "所有WiFi网络连接失败（已尝试 %d 个网络）", WIFI_NETWORK_COUNT);
                xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
            }
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "成功连接到WiFi [%s]，获得IP地址: " IPSTR, 
                 wifi_networks[s_current_wifi_index].ssid, IP2STR(&event->ip_info.ip));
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

/* 计算并输出功耗统计 */
static void print_power_stats(void)
{
    // 获取当前时间
    uint64_t current_time_us = esp_timer_get_time();
    s_power_stats.total_time_us = current_time_us - s_power_stats.start_time_us;
    
    // 计算各状态的时间（微秒转秒）
    double wifi_idle_time_s = s_power_stats.wifi_idle_time_us / 1000000.0;
    double http_request_time_s = s_power_stats.http_request_time_us / 1000000.0;
    double total_time_s = s_power_stats.total_time_us / 1000000.0;
    
    // 计算加权平均电流（mA）
    double avg_current_ma = 0;
    if (total_time_s > 0) {
        avg_current_ma = (wifi_idle_time_s * POWER_WIFI_IDLE_MA + 
                         http_request_time_s * POWER_HTTP_REQUEST_MA) / total_time_s;
    }
    
    // 计算功耗（mAh = 平均电流(mA) × 时间(小时)）
    double power_consumption_mah = avg_current_ma * (total_time_s / 3600.0);
    
    // 计算一天的功耗（mAh）
    double power_per_day_mah = avg_current_ma * 24.0;
    
    // 计算一天的功耗（mWh，假设3.3V供电）
    double power_per_day_mwh = power_per_day_mah * 3.3;
    
    // 计算预期HTTP请求次数（基于定时器间隔）
    uint32_t expected_requests = (uint32_t)(total_time_s / HTTP_INTERVAL_SEC);
    
    // 输出功耗统计
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "📊 功耗统计信息");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "运行时间: %.2f 小时 (%.0f 秒)", total_time_s / 3600.0, total_time_s);
    ESP_LOGI(TAG, "预期HTTP请求次数: %lu (每%d秒一次)", expected_requests, HTTP_INTERVAL_SEC);
    ESP_LOGI(TAG, "WiFi空闲时间: %.2f 秒 (%.1f%%)", wifi_idle_time_s, 
             (total_time_s > 0) ? (wifi_idle_time_s / total_time_s * 100) : 0);
    ESP_LOGI(TAG, "HTTP请求时间: %.2f 秒 (%.1f%%)", http_request_time_s,
             (total_time_s > 0) ? (http_request_time_s / total_time_s * 100) : 0);
    ESP_LOGI(TAG, "----------------------------------------");
    ESP_LOGI(TAG, "平均电流: %.2f mA", avg_current_ma);
    ESP_LOGI(TAG, "已消耗电量: %.2f mAh", power_consumption_mah);
    ESP_LOGI(TAG, "----------------------------------------");
    ESP_LOGI(TAG, "📈 一天功耗估算:");
    ESP_LOGI(TAG, "  电量消耗: %.2f mAh/天", power_per_day_mah);
    ESP_LOGI(TAG, "  能量消耗: %.2f mWh/天", power_per_day_mwh);
    ESP_LOGI(TAG, "  平均电流: %.2f mA", avg_current_ma);
    ESP_LOGI(TAG, "========================================");
}

/* 功耗监控定时器回调 */
void power_monitor_timer_callback(void* arg)
{
    print_power_stats();
}

/* 执行HTTP GET请求 */
static void perform_http_request(void)
{
    uint64_t request_start_time = esp_timer_get_time();
    
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "开始发送HTTP请求到: %s", HTTP_URL);
    ESP_LOGI(TAG, "超时时间: %d 毫秒", HTTP_TIMEOUT_MS);
    
    esp_http_client_config_t config = {
        .url = HTTP_URL,
        .event_handler = http_event_handler,
        .timeout_ms = HTTP_TIMEOUT_MS,
        .skip_cert_common_name_check = true,  // 跳过证书通用名称检查（用于测试，生产环境建议设为false）
        .keep_alive_enable = true,             // 启用HTTP Keep-Alive
        .keep_alive_idle = 5,                  // Keep-Alive空闲时间（秒）
        .keep_alive_interval = 5,              // Keep-Alive探测间隔（秒）
        .keep_alive_count = 3,                 // Keep-Alive探测次数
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
        } else if (err == ESP_ERR_HTTP_WRITE_DATA) {
            ESP_LOGE(TAG, "错误类型: 写入数据失败");
        } else if (err == ESP_ERR_HTTP_FETCH_HEADER) {
            ESP_LOGE(TAG, "错误类型: 获取响应头失败");
        } else if (err == ESP_ERR_TIMEOUT) {
            ESP_LOGE(TAG, "错误类型: 请求超时");
            ESP_LOGE(TAG, "建议: 增加超时时间或检查网络连接");
        }
        
        ESP_LOGE(TAG, "========================================");
    }
    
    // 统计HTTP请求时间
    uint64_t request_end_time = esp_timer_get_time();
    uint64_t request_duration = request_end_time - request_start_time;
    s_power_stats.http_request_time_us += request_duration;
    
    // 更新总时间和WiFi空闲时间
    s_power_stats.total_time_us = request_end_time - s_power_stats.start_time_us;
    s_power_stats.wifi_idle_time_us = s_power_stats.total_time_us - s_power_stats.http_request_time_us;
    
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

    // 配置第一个WiFi网络
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = "",
            .password = "",
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    strncpy((char*)wifi_config.sta.ssid, wifi_networks[0].ssid, sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char*)wifi_config.sta.password, wifi_networks[0].password, sizeof(wifi_config.sta.password) - 1);
    
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "WiFi初始化完成，配置了 %d 个WiFi网络", WIFI_NETWORK_COUNT);
    ESP_LOGI(TAG, "正在连接第一个WiFi: %s", wifi_networks[0].ssid);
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
        
        // 初始化功耗统计
        s_power_stats.start_time_us = esp_timer_get_time();
        s_power_stats.total_time_us = 0;
        s_power_stats.wifi_idle_time_us = 0;
        s_power_stats.http_request_time_us = 0;
        
        // 创建HTTP请求定时器
        const esp_timer_create_args_t timer_args = {
            .callback = &http_timer_callback,
            .name = "http_timer"
        };
        esp_timer_handle_t http_timer;
        ESP_ERROR_CHECK(esp_timer_create(&timer_args, &http_timer));
        ESP_ERROR_CHECK(esp_timer_start_periodic(http_timer, HTTP_INTERVAL_SEC * 1000000));
        
        // 创建功耗监控定时器
        const esp_timer_create_args_t power_monitor_timer_args = {
            .callback = &power_monitor_timer_callback,
            .name = "power_monitor_timer"
        };
        esp_timer_handle_t power_monitor_timer;
        ESP_ERROR_CHECK(esp_timer_create(&power_monitor_timer_args, &power_monitor_timer));
        ESP_ERROR_CHECK(esp_timer_start_periodic(power_monitor_timer, POWER_MONITOR_INTERVAL_SEC * 1000000));
        
        ESP_LOGI(TAG, "定时器已启动，每 %d 秒发送一次HTTP请求", HTTP_INTERVAL_SEC);
        ESP_LOGI(TAG, "功耗监控已启动，每 %d 秒输出一次功耗统计", POWER_MONITOR_INTERVAL_SEC);
        
        // 立即执行一次HTTP请求
        perform_http_request();
        
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGI(TAG, "WiFi连接失败，已达到最大重试次数");
    } else {
        ESP_LOGE(TAG, "未知事件");
    }
}

