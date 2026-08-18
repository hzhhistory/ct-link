#ifndef CTL_PARSER_H__
#define CTL_PARSER_H__

#include <stdint.h>
#include "ctl_proto.h"
#include "ctl_lock.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint16_t search_index;
} CT_UNPACK_CTX_T;

/* Initialize parser context for one route/channel. */
void ct_unpack_ctx_init(CT_UNPACK_CTX_T *ctx);

/* Reset parser stream state. */
void ct_unpack_ctx_reset(CT_UNPACK_CTX_T *ctx);

/*
 * Thread-safe unpack API:
 * - Each route/channel should use an independent CT_UNPACK_CTX_T.
 * - If lock callbacks are set, lock/unlock are called around parsing.
 */
uint16_t Unpack_data_threadsafe(
    CT_UNPACK_CTX_T *ctx,
    volatile uint8_t *parse_data,
    uint16_t parse_cap,
    const uint8_t *received_data,
    uint16_t data_len,
    const void *head);

#ifdef __cplusplus
}
#endif

#endif
