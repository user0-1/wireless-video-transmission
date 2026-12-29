#include "wifi_softap.h"

#include <string.h>

#include "esp_check.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"

static const char *TAG = "wifi_ap";

esp_err_t demo_wifi_softap_start(void)
{
    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "netif init failed");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "event loop init failed");

    esp_netif_t *ap_netif = esp_netif_create_default_wifi_ap();
    if (ap_netif == NULL) {
        ESP_LOGE(TAG, "Failed to create default AP netif");
        return ESP_FAIL;
    }

    wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&init_config), TAG, "Wi-Fi init failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_AP), TAG, "set AP mode failed");

    wifi_config_t wifi_config = {0};
    wifi_config.ap.channel = 1;
    wifi_config.ap.max_connection = 4;
    wifi_config.ap.beacon_interval = 100;
    wifi_config.ap.pmf_cfg.capable = true;
    wifi_config.ap.pmf_cfg.required = false;

    size_t ssid_length = strlen(CONFIG_CAM_DEMO_WIFI_SSID);
    size_t password_length = strlen(CONFIG_CAM_DEMO_WIFI_PASSWORD);
    if (ssid_length == 0 || ssid_length >= sizeof(wifi_config.ap.ssid)) {
        ESP_LOGE(TAG, "SSID must contain 1..%u characters",
                 (unsigned)(sizeof(wifi_config.ap.ssid) - 1));
        return ESP_ERR_INVALID_ARG;
    }
    if (password_length > 0 && password_length < 8) {
        ESP_LOGE(TAG, "WPA2 password must be empty or at least 8 characters");
        return ESP_ERR_INVALID_ARG;
    }
    if (password_length >= sizeof(wifi_config.ap.password)) {
        ESP_LOGE(TAG, "Wi-Fi password is too long");
        return ESP_ERR_INVALID_ARG;
    }

    memcpy(wifi_config.ap.ssid, CONFIG_CAM_DEMO_WIFI_SSID, ssid_length);
    wifi_config.ap.ssid_len = ssid_length;
    memcpy(wifi_config.ap.password, CONFIG_CAM_DEMO_WIFI_PASSWORD, password_length);
    wifi_config.ap.authmode = password_length == 0 ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;

    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP, &wifi_config), TAG, "AP config failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW20), TAG, "set bandwidth failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), TAG, "disable modem sleep failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "Wi-Fi start failed");

    ESP_LOGI(TAG, "Soft-AP started: SSID=%s, channel=1, gateway=192.168.4.1",
             CONFIG_CAM_DEMO_WIFI_SSID);
    ESP_LOGI(TAG, "Video destination: %s:%d",
             CONFIG_CAM_DEMO_UDP_DESTINATION, CONFIG_CAM_DEMO_UDP_PORT);
    return ESP_OK;
}
