#include "mjp1.h"

#include <limits.h>
#include <string.h>

#include "esp_log.h"

static const char *TAG = "mjp1";

/* The capture path is single-threaded in this demo. */
static uint8_t s_packet[MJP1_HEADER_SIZE + MJP1_MAX_PAYLOAD];

static void put_u16_be(uint8_t *destination, uint16_t value)
{
    destination[0] = (uint8_t)(value >> 8);
    destination[1] = (uint8_t)value;
}

static void put_u32_be(uint8_t *destination, uint32_t value)
{
    destination[0] = (uint8_t)(value >> 24);
    destination[1] = (uint8_t)(value >> 16);
    destination[2] = (uint8_t)(value >> 8);
    destination[3] = (uint8_t)value;
}

static void put_u64_be(uint8_t *destination, uint64_t value)
{
    put_u32_be(destination, (uint32_t)(value >> 32));
    put_u32_be(destination + 4, (uint32_t)value);
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t length)
{
    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1U);
            crc = (crc >> 1) ^ (0xEDB88320U & mask);
        }
    }
    return crc;
}

uint32_t mjp1_crc32(const uint8_t *data, size_t length)
{
    return crc32_update(0xFFFFFFFFU, data, length) ^ 0xFFFFFFFFU;
}

esp_err_t mjp1_self_test(void)
{
    static const uint8_t check_string[] = "123456789";
    uint32_t result = mjp1_crc32(check_string, sizeof(check_string) - 1);
    if (result != 0xCBF43926U) {
        ESP_LOGE(TAG, "CRC32 self-test failed: got 0x%08lx", (unsigned long)result);
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "CRC32 self-test passed: 0x%08lx", (unsigned long)result);
    return ESP_OK;
}

esp_err_t mjp1_send_frame(int socket_fd,
                          const struct sockaddr_in *destination,
                          const mjp1_frame_meta_t *metadata,
                          const uint8_t *jpeg,
                          size_t jpeg_length)
{
    if (socket_fd < 0 || destination == NULL || metadata == NULL || jpeg == NULL ||
        jpeg_length == 0 || jpeg_length > UINT32_MAX) {
        return ESP_ERR_INVALID_ARG;
    }

    size_t fragment_count = (jpeg_length + MJP1_MAX_PAYLOAD - 1) / MJP1_MAX_PAYLOAD;
    if (fragment_count > MJP1_MAX_FRAGMENTS) {
        ESP_LOGE(TAG, "JPEG too large: %u bytes needs %u fragments",
                 (unsigned)jpeg_length, (unsigned)fragment_count);
        return ESP_ERR_INVALID_SIZE;
    }

    for (size_t index = 0; index < fragment_count; ++index) {
        size_t offset = index * MJP1_MAX_PAYLOAD;
        size_t payload_length = jpeg_length - offset;
        if (payload_length > MJP1_MAX_PAYLOAD) {
            payload_length = MJP1_MAX_PAYLOAD;
        }

        memset(s_packet, 0, MJP1_HEADER_SIZE);
        s_packet[0] = 'M';
        s_packet[1] = 'J';
        s_packet[2] = 'P';
        s_packet[3] = '1';
        s_packet[4] = 1; /* protocol version */
        s_packet[5] = 1; /* video fragment */

        uint16_t flags = 0;
        if (index == 0) {
            flags |= 0x0001U;
        }
        if (index == fragment_count - 1) {
            flags |= 0x0002U;
        }

        put_u16_be(s_packet + 6, flags);
        put_u16_be(s_packet + 8, MJP1_HEADER_SIZE);
        put_u16_be(s_packet + 10, (uint16_t)index);
        put_u16_be(s_packet + 12, (uint16_t)fragment_count);
        put_u16_be(s_packet + 14, (uint16_t)payload_length);
        put_u32_be(s_packet + 16, metadata->frame_id);
        put_u32_be(s_packet + 20, metadata->session_id);
        put_u32_be(s_packet + 24, metadata->config_version);
        put_u32_be(s_packet + 28, (uint32_t)jpeg_length);
        put_u64_be(s_packet + 32, metadata->timestamp_us);
        put_u32_be(s_packet + 40, (uint32_t)offset);

        memcpy(s_packet + MJP1_HEADER_SIZE, jpeg + offset, payload_length);
        uint32_t crc = crc32_update(0xFFFFFFFFU, s_packet, 44);
        crc = crc32_update(crc, jpeg + offset, payload_length) ^ 0xFFFFFFFFU;
        put_u32_be(s_packet + 44, crc);

        size_t datagram_length = MJP1_HEADER_SIZE + payload_length;
        int sent = sendto(socket_fd, s_packet, datagram_length, 0,
                          (const struct sockaddr *)destination, sizeof(*destination));
        if (sent < 0 || (size_t)sent != datagram_length) {
            ESP_LOGW(TAG, "sendto failed at fragment %u/%u: sent=%d, expected=%u",
                     (unsigned)index, (unsigned)fragment_count,
                     sent, (unsigned)datagram_length);
            return ESP_FAIL;
        }
    }

    return ESP_OK;
}
