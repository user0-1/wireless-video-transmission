#include <stdint.h>
#include <string.h>

#include "esp_camera.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"
#include "nvs_flash.h"

#include "camera_service.h"
#include "mjp1.h"
#include "wifi_softap.h"

static const char *TAG = "app";

static bool jpeg_is_complete(const camera_fb_t *frame)
{
    return frame != NULL && frame->buf != NULL && frame->len >= 4 &&
           frame->format == PIXFORMAT_JPEG &&
           frame->buf[0] == 0xFF && frame->buf[1] == 0xD8 &&
           frame->buf[frame->len - 2] == 0xFF && frame->buf[frame->len - 1] == 0xD9;
}

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 OV2640 UDP camera demo starting");

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    ESP_ERROR_CHECK(mjp1_self_test());
    ESP_ERROR_CHECK(demo_wifi_softap_start());
    ESP_ERROR_CHECK(camera_service_init());

    int socket_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (socket_fd < 0) {
        ESP_LOGE(TAG, "Unable to create UDP socket");
        return;
    }

    int broadcast_enabled = 1;
    if (setsockopt(socket_fd, SOL_SOCKET, SO_BROADCAST,
                   &broadcast_enabled, sizeof(broadcast_enabled)) < 0) {
        ESP_LOGE(TAG, "Unable to enable UDP broadcast");
        close(socket_fd);
        return;
    }

    struct timeval send_timeout = {
        .tv_sec = 0,
        .tv_usec = 20000,
    };
    (void)setsockopt(socket_fd, SOL_SOCKET, SO_SNDTIMEO,
                     &send_timeout, sizeof(send_timeout));

    struct sockaddr_in destination = {
        .sin_family = AF_INET,
        .sin_port = htons(CONFIG_CAM_DEMO_UDP_PORT),
    };
    destination.sin_addr.s_addr = inet_addr(CONFIG_CAM_DEMO_UDP_DESTINATION);

    uint32_t session_id = esp_random();
    if (session_id == 0) {
        session_id = 1;
    }
    uint32_t next_frame_id = 1;

    uint32_t captured_frames = 0;
    uint32_t sent_frames = 0;
    uint32_t bad_frames = 0;
    uint32_t send_errors = 0;
    uint32_t missed_frames = 0;
    uint64_t sent_jpeg_bytes = 0;
    int64_t last_report_us = esp_timer_get_time();
    TickType_t last_wake = xTaskGetTickCount();

    ESP_LOGI(TAG, "Streaming started: session_id=%lu, config_version=1",
             (unsigned long)session_id);

    while (true) {
        camera_fb_t *frame = esp_camera_fb_get();
        if (frame == NULL) {
            ++missed_frames;
            ESP_LOGW(TAG, "No camera frame available");
            vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(CONFIG_CAM_DEMO_FRAME_PERIOD_MS));
            continue;
        }

        mjp1_frame_meta_t metadata = {
            .session_id = session_id,
            .frame_id = next_frame_id++,
            .config_version = 1,
            .timestamp_us = (uint64_t)esp_timer_get_time(),
        };
        ++captured_frames;

        if (!jpeg_is_complete(frame)) {
            ++bad_frames;
            ESP_LOGW(TAG, "Rejected incomplete/non-JPEG frame: len=%u, format=%d",
                     (unsigned)frame->len, frame->format);
        } else {
            err = mjp1_send_frame(socket_fd, &destination, &metadata,
                                  frame->buf, frame->len);
            if (err == ESP_OK) {
                ++sent_frames;
                sent_jpeg_bytes += frame->len;
            } else {
                ++send_errors;
            }
        }

        esp_camera_fb_return(frame);

        int64_t now_us = esp_timer_get_time();
        if (now_us - last_report_us >= 5000000LL) {
            ESP_LOGI(TAG,
                     "stats captured=%lu sent=%lu bad=%lu tx_err=%lu no_frame=%lu jpeg_bytes=%llu heap=%u psram=%u",
                     (unsigned long)captured_frames,
                     (unsigned long)sent_frames,
                     (unsigned long)bad_frames,
                     (unsigned long)send_errors,
                     (unsigned long)missed_frames,
                     (unsigned long long)sent_jpeg_bytes,
                     (unsigned)esp_get_free_heap_size(),
                     (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
            last_report_us = now_us;
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(CONFIG_CAM_DEMO_FRAME_PERIOD_MS));
    }
}
