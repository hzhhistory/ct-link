/*
 * @Date: 2025-04-23 09:17:40
 * @LastEditors: zhenghaoHeng
 * @LastEditTime: 2025-05-16 18:26:35
 * @FilePath: /ct-link/con_pack/ctl_packet.h
 * @Describe: 
 */

#ifndef CTL_PACKET_H__
#define CTL_PACKET_H__
#include <stdint.h>
#include"ctl_proto.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
*帧头       uint8_t	        起始字节：0XAF
*协议版本    uint8_t	    使用的协议版本号：当前为0X01
*负载长度    uint8_t	    数据段内容长度
*指令        uint8_t	    指令编号
*头校验      uint8_t	    协议版本+负载长度+指令的和校验
*发送者      uint8_t        协议发送者
*接收者      uint8_t        协议接收者
*数据负载     uint8_tXn	    负载内容
*CRC校验     uint32_t	    数据负载段的CRC校验值
*/

uint16_t packet_data(
    uint8_t* buffer,
    uint16_t buffer_cap,
    const void *head,
    const uint8_t *data,
    uint8_t data_len);

uint32_t CRC32Software(const unsigned char *pData, unsigned short Length);

/* Non-thread-safe stream parser (single route only; prefer Unpack_data_threadsafe). */
uint16_t Unpack_data(
    volatile uint8_t* parse_data, 
    uint16_t parse_cap,
    const uint8_t* received_data, 
    uint16_t data_len, 
    const void *head
    ) ;

/* For multi-route + thread-safe parsing, see ctl_parser.h. */


/* MessageData points to a full CT-Link frame with explicit length. */
typedef CT_STATUS_T (*SendMessage)(const uint8_t *MessageData, uint16_t MessageLen);
typedef uint16_t (*ReceMessage)(uint8_t *GetMessage, uint16_t MaxLen);

/* Extended callbacks for parameterized heartbeat exchange. */
typedef CT_STATUS_T (*SendMessageEx)(const uint8_t *MessageData, uint16_t MessageLen);
typedef uint16_t (*ReceMessageEx)(uint8_t *GetMessage, uint16_t MaxLen);

typedef struct
{
    pack_head tx_head;
    const uint8_t *tx_payload;
    uint8_t tx_payload_len;
    uint8_t retry_times;
    CMD_t expected_cmd;
    uint8_t check_route;
    uint8_t check_first_payload;
    uint8_t expected_first_payload;
} CT_HEARTBEAT_CFG_T;

typedef struct
{
    pack_head rx_head;
    uint8_t *rx_payload;
    uint16_t rx_payload_cap;
    uint16_t rx_payload_len;
} CT_HEARTBEAT_RESULT_T;

/*
 * Parameterized heartbeat:
 * - Builds packet from cfg->tx_head + cfg->tx_payload
 * - Sends by callback, receives frame, then unpacks automatically
 * - Writes unpack result into result
 */
CT_STATUS_T CT_handle_param(
    SendMessageEx send,
    ReceMessageEx rece,
    const CT_HEARTBEAT_CFG_T *cfg,
    CT_HEARTBEAT_RESULT_T *result);


CT_STATUS_T CT_handle(SendMessage send,ReceMessage rece,volatile uint8_t *Data,pack_head head);

#ifdef __cplusplus
}
#endif
#endif