#pragma once

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "lwip/sockets.h"

#define MJP1_HEADER_SIZE       48
#define MJP1_MAX_PAYLOAD       1400
#define MJP1_MAX_FRAGMENTS     1024

typedef struct {
    uint32_t session_id;
    uint32_t frame_id;
    uint32_t config_version;
    uint64_t timestamp_us;
} mjp1_frame_meta_t;

uint32_t mjp1_crc32(const uint8_t *data, size_t length);
esp_err_t mjp1_self_test(void);
esp_err_t mjp1_send_frame(int socket_fd,
                          const struct sockaddr_in *destination,
                          const mjp1_frame_meta_t *metadata,
                          const uint8_t *jpeg,
                          size_t jpeg_length);
