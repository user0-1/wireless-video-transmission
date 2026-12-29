#include "camera_service.h"

#include "esp_camera.h"
#include "esp_heap_caps.h"
#include "esp_log.h"

#include "camera_pins.h"

static const char *TAG = "camera";

esp_err_t camera_service_init(void)
{
    camera_config_t config = {0};

    config.pin_pwdn = CAM_PIN_PWDN;
    config.pin_reset = CAM_PIN_RESET;
    config.pin_xclk = CAM_PIN_XCLK;
    config.pin_sccb_sda = CAM_PIN_SIOD;
    config.pin_sccb_scl = CAM_PIN_SIOC;
    config.pin_d0 = CAM_PIN_D0;
    config.pin_d1 = CAM_PIN_D1;
    config.pin_d2 = CAM_PIN_D2;
    config.pin_d3 = CAM_PIN_D3;
    config.pin_d4 = CAM_PIN_D4;
    config.pin_d5 = CAM_PIN_D5;
    config.pin_d6 = CAM_PIN_D6;
    config.pin_d7 = CAM_PIN_D7;
    config.pin_vsync = CAM_PIN_VSYNC;
    config.pin_href = CAM_PIN_HREF;
    config.pin_pclk = CAM_PIN_PCLK;
    config.sccb_i2c_port = 0;

    config.xclk_freq_hz = 20000000;
    config.ledc_timer = LEDC_TIMER_0;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.pixel_format = PIXFORMAT_JPEG;
#if CONFIG_CAM_DEMO_FRAMESIZE_QVGA
    config.frame_size = FRAMESIZE_QVGA;
#else
    config.frame_size = FRAMESIZE_VGA;
#endif
    config.jpeg_quality = CONFIG_CAM_DEMO_JPEG_QUALITY;
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.grab_mode = CAMERA_GRAB_LATEST;

    ESP_LOGI(TAG, "PSRAM free before camera init: %u bytes",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed: %s (0x%x)", esp_err_to_name(err), err);
        ESP_LOGE(TAG, "Check 3.3 V power, FPC orientation, SCCB pull-ups and GPIO map");
        return err;
    }

    sensor_t *sensor = esp_camera_sensor_get();
    if (sensor != NULL) {
        ESP_LOGI(TAG, "Sensor PID=0x%02x, JPEG quality=%d", sensor->id.PID, config.jpeg_quality);
    }

#if CONFIG_CAM_DEMO_FRAMESIZE_QVGA
    ESP_LOGI(TAG, "Camera ready: QVGA 320x240, XCLK=20 MHz, frame buffers=2 in PSRAM");
#else
    ESP_LOGI(TAG, "Camera ready: VGA 640x480, XCLK=20 MHz, frame buffers=2 in PSRAM");
#endif
    return ESP_OK;
}
