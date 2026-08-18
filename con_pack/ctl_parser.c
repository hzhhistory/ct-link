#include "ctl_parser.h"

#include <string.h>
#include "ctl_packet.h"

static void ct_unpack_lock_with_port(const CT_UNPACK_PORT_T *port)
{
    if (port != NULL && port->lock != NULL) {
        port->lock(port->lock_ctx);
    }
}

static void ct_unpack_unlock_with_port(const CT_UNPACK_PORT_T *port)
{
    if (port != NULL && port->unlock != NULL) {
        port->unlock(port->lock_ctx);
    }
}

void ct_unpack_ctx_init(CT_UNPACK_CTX_T *ctx)
{
    if (ctx == NULL) {
        return;
    }
    memset(ctx, 0, sizeof(*ctx));
}

void ct_unpack_ctx_reset(CT_UNPACK_CTX_T *ctx)
{
    if (ctx == NULL) {
        return;
    }
    ctx->search_index = 0;
}

uint16_t Unpack_data_threadsafe(
    CT_UNPACK_CTX_T *ctx,
    volatile uint8_t *parse_data,
    uint16_t parse_cap,
    const uint8_t *received_data,
    uint16_t data_len,
    const void *head)
{
    uint16_t frame_start;
    pack_head *header = (pack_head *)head;
    CT_UNPACK_PORT_T port = {0};

    if (ctx == NULL || parse_data == NULL || received_data == NULL || header == NULL || parse_cap == 0) {
        return 0;
    }

    ct_unpack_port_get(&port);
    ct_unpack_lock_with_port(&port);

    for (; ctx->search_index < data_len; ctx->search_index++) {
        if (received_data[ctx->search_index] != SOF_head) {
            continue;
        }
        frame_start = ctx->search_index;

        if ((data_len - frame_start) < 11) {
            ctx->search_index = frame_start;
            ct_unpack_unlock_with_port(&port);
            return 0;
        }

        {
            uint8_t protocol_ver = received_data[frame_start + 1];
            uint8_t payload_len = received_data[frame_start + 2];
            uint8_t cmd = received_data[frame_start + 3];
            uint8_t header_checksum = received_data[frame_start + 4];
            uint8_t sender = received_data[frame_start + 5];
            uint8_t recever = received_data[frame_start + 6];
            uint8_t calc_header_checksum = (uint8_t)(protocol_ver + payload_len + cmd);

            if (calc_header_checksum != header_checksum) {
                ctx->search_index = frame_start + 1;
                continue;
            }

            {
                uint16_t total_frame_len = (uint16_t)(11 + payload_len);
                const uint8_t *payload_ptr;
                const uint8_t *crc_ptr;
                uint32_t received_crc;
                uint32_t calculated_crc;

                if ((data_len - frame_start) < total_frame_len) {
                    ctx->search_index = frame_start;
                    ct_unpack_unlock_with_port(&port);
                    return 0;
                }

                payload_ptr = &received_data[frame_start + 7];
                crc_ptr = &received_data[frame_start + 7 + payload_len];
                received_crc = ((uint32_t)crc_ptr[0] << 24) |
                               ((uint32_t)crc_ptr[1] << 16) |
                               ((uint32_t)crc_ptr[2] << 8) |
                               (uint32_t)crc_ptr[3];
                calculated_crc = CRC32Software(payload_ptr, payload_len);

                if (calculated_crc != received_crc) {
                    ctx->search_index = frame_start + 1;
                    continue;
                }

                header->CMD = (CMD_t)cmd;
                header->send = sender;
                header->recever = recever;

                if (payload_len > parse_cap) {
                    ctx->search_index = frame_start + total_frame_len;
                    continue;
                }

                if (payload_len > 0) {
                    memcpy((uint8_t *)parse_data, payload_ptr, payload_len);
                }

                ctx->search_index = frame_start + total_frame_len;
                ct_unpack_unlock_with_port(&port);
                return payload_len;
            }
        }
    }

    ctx->search_index = 0;
    ct_unpack_unlock_with_port(&port);
    return 0;
}
