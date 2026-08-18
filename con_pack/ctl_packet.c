#include"ctl_packet.h"
#include "ctl_parser.h"
#include <string.h>

#ifndef CTL_HEARTBEAT_USE_THREADSAFE_UNPACK
#error "CTL_HEARTBEAT_USE_THREADSAFE_UNPACK must be defined by build system (0 or 1)."
#endif

const unsigned int Crc32Table[256] =
{
    0x00000000, 0x04C11DB7, 0x09823B6E, 0x0D4326D9, 0x130476DC, 0x17C56B6B, 0x1A864DB2, 0x1E475005,
    0x2608EDB8, 0x22C9F00F, 0x2F8AD6D6, 0x2B4BCB61, 0x350C9B64, 0x31CD86D3, 0x3C8EA00A, 0x384FBDBD,
    0x4C11DB70, 0x48D0C6C7, 0x4593E01E, 0x4152FDA9, 0x5F15ADAC, 0x5BD4B01B, 0x569796C2, 0x52568B75,
    0x6A1936C8, 0x6ED82B7F, 0x639B0DA6, 0x675A1011, 0x791D4014, 0x7DDC5DA3, 0x709F7B7A, 0x745E66CD,
    0x9823B6E0, 0x9CE2AB57, 0x91A18D8E, 0x95609039, 0x8B27C03C, 0x8FE6DD8B, 0x82A5FB52, 0x8664E6E5,
    0xBE2B5B58, 0xBAEA46EF, 0xB7A96036, 0xB3687D81, 0xAD2F2D84, 0xA9EE3033, 0xA4AD16EA, 0xA06C0B5D,
    0xD4326D90, 0xD0F37027, 0xDDB056FE, 0xD9714B49, 0xC7361B4C, 0xC3F706FB, 0xCEB42022, 0xCA753D95,
    0xF23A8028, 0xF6FB9D9F, 0xFBB8BB46, 0xFF79A6F1, 0xE13EF6F4, 0xE5FFEB43, 0xE8BCCD9A, 0xEC7DD02D,
    0x34867077, 0x30476DC0, 0x3D044B19, 0x39C556AE, 0x278206AB, 0x23431B1C, 0x2E003DC5, 0x2AC12072,
    0x128E9DCF, 0x164F8078, 0x1B0CA6A1, 0x1FCDBB16, 0x018AEB13, 0x054BF6A4, 0x0808D07D, 0x0CC9CDCA,
    0x7897AB07, 0x7C56B6B0, 0x71159069, 0x75D48DDE, 0x6B93DDDB, 0x6F52C06C, 0x6211E6B5, 0x66D0FB02,
    0x5E9F46BF, 0x5A5E5B08, 0x571D7DD1, 0x53DC6066, 0x4D9B3063, 0x495A2DD4, 0x44190B0D, 0x40D816BA,
    0xACA5C697, 0xA864DB20, 0xA527FDF9, 0xA1E6E04E, 0xBFA1B04B, 0xBB60ADFC, 0xB6238B25, 0xB2E29692,
    0x8AAD2B2F, 0x8E6C3698, 0x832F1041, 0x87EE0DF6, 0x99A95DF3, 0x9D684044, 0x902B669D, 0x94EA7B2A,
    0xE0B41DE7, 0xE4750050, 0xE9362689, 0xEDF73B3E, 0xF3B06B3B, 0xF771768C, 0xFA325055, 0xFEF34DE2,
    0xC6BCF05F, 0xC27DEDE8, 0xCF3ECB31, 0xCBFFD686, 0xD5B88683, 0xD1799B34, 0xDC3ABDED, 0xD8FBA05A,
    0x690CE0EE, 0x6DCDFD59, 0x608EDB80, 0x644FC637, 0x7A089632, 0x7EC98B85, 0x738AAD5C, 0x774BB0EB,
    0x4F040D56, 0x4BC510E1, 0x46863638, 0x42472B8F, 0x5C007B8A, 0x58C1663D, 0x558240E4, 0x51435D53,
    0x251D3B9E, 0x21DC2629, 0x2C9F00F0, 0x285E1D47, 0x36194D42, 0x32D850F5, 0x3F9B762C, 0x3B5A6B9B,
    0x0315D626, 0x07D4CB91, 0x0A97ED48, 0x0E56F0FF, 0x1011A0FA, 0x14D0BD4D, 0x19939B94, 0x1D528623,
    0xF12F560E, 0xF5EE4BB9, 0xF8AD6D60, 0xFC6C70D7, 0xE22B20D2, 0xE6EA3D65, 0xEBA91BBC, 0xEF68060B,
    0xD727BBB6, 0xD3E6A601, 0xDEA580D8, 0xDA649D6F, 0xC423CD6A, 0xC0E2D0DD, 0xCDA1F604, 0xC960EBB3,
    0xBD3E8D7E, 0xB9FF90C9, 0xB4BCB610, 0xB07DABA7, 0xAE3AFBA2, 0xAAFBE615, 0xA7B8C0CC, 0xA379DD7B,
    0x9B3660C6, 0x9FF77D71, 0x92B45BA8, 0x9675461F, 0x8832161A, 0x8CF30BAD, 0x81B02D74, 0x857130C3,
    0x5D8A9099, 0x594B8D2E, 0x5408ABF7, 0x50C9B640, 0x4E8EE645, 0x4A4FFBF2, 0x470CDD2B, 0x43CDC09C,
    0x7B827D21, 0x7F436096, 0x7200464F, 0x76C15BF8, 0x68860BFD, 0x6C47164A, 0x61043093, 0x65C52D24,
    0x119B4BE9, 0x155A565E, 0x18197087, 0x1CD86D30, 0x029F3D35, 0x065E2082, 0x0B1D065B, 0x0FDC1BEC,
    0x3793A651, 0x3352BBE6, 0x3E119D3F, 0x3AD08088, 0x2497D08D, 0x2056CD3A, 0x2D15EBE3, 0x29D4F654,
    0xC5A92679, 0xC1683BCE, 0xCC2B1D17, 0xC8EA00A0, 0xD6AD50A5, 0xD26C4D12, 0xDF2F6BCB, 0xDBEE767C,
    0xE3A1CBC1, 0xE760D676, 0xEA23F0AF, 0xEEE2ED18, 0xF0A5BD1D, 0xF464A0AA, 0xF9278673, 0xFDE69BC4,
    0x89B8FD09, 0x8D79E0BE, 0x803AC667, 0x84FBDBD0, 0x9ABC8BD5, 0x9E7D9662, 0x933EB0BB, 0x97FFAD0C,
    0xAFB010B1, 0xAB710D06, 0xA6322BDF, 0xA2F33668, 0xBCB4666D, 0xB8757BDA, 0xB5365D03, 0xB1F740B4
};

unsigned int CRC32Software(const unsigned char *pData, unsigned short Length)
{
    unsigned int nReg;
    unsigned int nTemp = 0;
    unsigned short i, n;
    nReg = 0xFFFFFFFF;
    for (n = 0; n < Length; n++)
    {
        nReg ^= (unsigned int)pData[n];
        for (i = 0; i < 4; i++)
        {
            nTemp = Crc32Table[(unsigned char)((nReg >> 24) & 0xff)];
            nReg <<= 8;
            nReg ^= nTemp;
        }
    }
    return nReg;
}


/*Pack bag--------------------------------------------*/

uint16_t packet_data(
    uint8_t* buffer,
    uint16_t buffer_cap,
    const void *head,
    const uint8_t *data,
    uint8_t data_len) 
{
    uint16_t total_len = (uint16_t)(11 + data_len);
    const pack_head *header=(const pack_head *)head;   

    if (buffer == NULL || head == NULL || total_len > buffer_cap) {
        return 0;
    }
    // 1. 填充头部
    buffer[0] = SOF_head;     // 帧头（0xAF）
    buffer[1] = SOF_Vers;     // 协议版本
    buffer[2] = data_len;     // 负载长度（1字节）
    buffer[3] = header->CMD;     // 指令
    buffer[4] = (uint8_t)(SOF_Vers + data_len + header->CMD); // 头校验（和校验）
    buffer[5]=header->send;
    buffer[6]=header->recever;

    // 2. 拷贝数据负载（关键修正：移除 sizeof(int)）
    if (data_len > 0 && data != NULL) {
        memcpy(buffer + 7, data, data_len); // 正确复制 data_len 字节
    }

    // 3. 计算 CRC32（仅针对数据负载段，而非整个头部）
    uint32_t crc_va = CRC32Software(buffer + 7, data_len); // 修正范围

    // 4. 填充 CRC（大端序，关键修正）
    buffer[7 + data_len]     = (crc_va >> 24) & 0xFF; // 最高字节在前
    buffer[7 + data_len + 1] = (crc_va >> 16) & 0xFF;
    buffer[7 + data_len + 2] = (crc_va >> 8)  & 0xFF;
    buffer[7 + data_len + 3] = crc_va & 0xFF;

    // 5. 返回总长度（帧头1 + 头部4 + 数据负载 + CRC4）
    return total_len; 
}

/*Parse Pack------------------------------------------------*/

// uint8_t Unpack_data(uint8_t *parse_data, const uint8_t* received_data, uint16_t data_len, uint8_t CMD) {
//     static uint16_t search_index = 0;
//     uint16_t frame_start;

//     for (; search_index < data_len; search_index++) {
//         if (received_data[search_index] != 0xAF) {
//             continue;
//         }

//         frame_start = search_index;

//         // 检查剩余数据长度是否足够解析头部
//         if ((data_len - frame_start) < 9) {
//             search_index = frame_start;  // 可能后续数据补齐后有效，暂时保留
//             return 0;
//         }

//         // 提取并验证帧长度
//         uint16_t total_len = received_data[frame_start+2];
      
//         if (total_len <5 || (data_len - frame_start) < total_len) {
//             search_index = frame_start + 1;  // 跳过当前无效帧头
//             continue;  // 继续查找下一个帧头
//         }

//         // 有效帧，提取数据
//         CMD=received_data[frame_start+3];
//         uint8_t copy_len = total_len - 5;

//         if (copy_len > 0) {
//             memcpy(parse_data, &received_data[frame_start+5], copy_len);
//         }

//         search_index = frame_start + total_len;  // 移动索引到下一帧
//         return copy_len;
//     }

//     search_index = 0;  // 遍历完成，重置索引
//     return 0;
// }

uint16_t Unpack_data(
    volatile uint8_t* parse_data, 
    uint16_t parse_cap,
    const uint8_t* received_data, 
    uint16_t data_len, 
    const void *head
) 
{
    pack_head *header=(pack_head *)head;
    static uint16_t search_index = 0;  // 静态变量保持搜索位置
    uint16_t frame_start;

    if (parse_data == NULL || received_data == NULL || head == NULL || parse_cap == 0) {
        return 0;
    }

    for (; search_index < data_len; search_index++) {
        // 1. 查找帧头 0xAF
        if (received_data[search_index] != 0xAF) {
            continue;
        }
        frame_start = search_index;

        // 2. 检查剩余数据是否足够解析头部（帧头1B + 头部4B + CRC4B = 9B）
        if ((data_len - frame_start) < 11) {  // 至少需要 9 字节（头部+CRC）
            search_index = frame_start;      // 保留当前帧头位置
            return 0;
        }

        // 3. 解析头部字段（按协议定义）
        uint8_t protocol_ver = received_data[frame_start + 1];  // 协议版本
        uint8_t payload_len  = received_data[frame_start + 2];  // 负载长度
        uint8_t cmd          = received_data[frame_start + 3];  // 指令
        uint8_t header_checksum = received_data[frame_start + 4]; // 头校验
        uint8_t sender=received_data[frame_start + 5];
        uint8_t recever=received_data[frame_start + 6];

        // 4. 验证头校验（协议版本 + 负载长度 + 指令的和校验）
        uint8_t calc_header_checksum = protocol_ver + payload_len + cmd;
        if (calc_header_checksum != header_checksum) {
            search_index = frame_start + 1; // 校验失败，跳过当前帧头
            continue;
        }

        // 5. 计算总帧长度（帧头1B + 头部4B + 负载N + CRC4B = 9 + payload_len）
        uint16_t total_frame_len = 11 + payload_len;
        if ((data_len - frame_start) < total_frame_len) {
            search_index = frame_start; // 数据不足，保留帧头
            return 0;
        }

        if (payload_len > parse_cap) {
            search_index = frame_start + total_frame_len;
            continue;
        }

        // 6. 提取接收到的CRC（大端序，4字节）
        const uint8_t* crc_ptr = &received_data[frame_start + 7 + payload_len];
        uint32_t received_crc = 
            ((uint32_t)crc_ptr[0] << 24) |
            ((uint32_t)crc_ptr[1] << 16) |
            ((uint32_t)crc_ptr[2] << 8)  |
            (uint32_t)crc_ptr[3];

        // 7. 计算数据负载的CRC（范围：数据负载段）
        const uint8_t* payload_ptr = &received_data[frame_start + 7];
        uint32_t calculated_crc = CRC32Software(payload_ptr, payload_len);

        // 8. 验证CRC
        if (calculated_crc != received_crc) {
           
            search_index = frame_start + 1; // CRC校验失败，跳过当前帧头
            continue;
        }

        // 9. 提取指令和数据
        header->CMD=cmd;
        header->send=sender;
        header->recever=recever;
        if (payload_len > 0) {
            memcpy((uint8_t *)parse_data, payload_ptr, payload_len);
        }

        // 10. 更新搜索索引到下一帧
        search_index = frame_start + total_frame_len;
        return payload_len;
    }

    // 遍历完成，重置搜索索引
    search_index = 0;
    return 0;
}


/*heart handle--------------------------------------------------------------------*/

CT_STATUS_T CT_handle_param(
    SendMessageEx send,
    ReceMessageEx rece,
    const CT_HEARTBEAT_CFG_T *cfg,
    CT_HEARTBEAT_RESULT_T *result)
{
    uint8_t tx_frame[266] = {0};
    uint8_t rx_frame[266] = {0};
    uint8_t parsed_payload[255] = {0};
    uint8_t default_payload = HEART;
    uint16_t tx_len;
    uint8_t retry;
    uint8_t max_retry;
#if CTL_HEARTBEAT_USE_THREADSAFE_UNPACK
    CT_UNPACK_CTX_T unpack_ctx;
#endif

    if (send == NULL || rece == NULL || cfg == NULL || result == NULL) {
        return CT_ERR;
    }

#if CTL_HEARTBEAT_USE_THREADSAFE_UNPACK
    ct_unpack_ctx_init(&unpack_ctx);
#endif

    if (cfg->tx_payload != NULL && cfg->tx_payload_len > 0) {
        tx_len = packet_data(tx_frame, sizeof(tx_frame), &cfg->tx_head, cfg->tx_payload, cfg->tx_payload_len);
    } else {
        pack_head tx_head = cfg->tx_head;
        tx_head.CMD = CMDHEART;
        tx_len = packet_data(tx_frame, sizeof(tx_frame), &tx_head, &default_payload, 1);
    }

    if (tx_len == 0) {
        return CT_ERR;
    }

    max_retry = (cfg->retry_times == 0) ? 3 : cfg->retry_times;
    result->rx_payload_len = 0;

    for (retry = 0; retry < max_retry; retry++) {
        pack_head ack_head = {0};
        uint16_t rx_len;
        uint16_t payload_len;

        if (send(tx_frame, tx_len) != CT_OK) {
            continue;
        }

        rx_len = rece(rx_frame, sizeof(rx_frame));
        if (rx_len == 0 || rx_len > sizeof(rx_frame)) {
            continue;
        }

#if CTL_HEARTBEAT_USE_THREADSAFE_UNPACK
        ct_unpack_ctx_reset(&unpack_ctx);
        payload_len = Unpack_data_threadsafe(&unpack_ctx, parsed_payload, sizeof(parsed_payload), rx_frame, rx_len, &ack_head);
#else
        payload_len = Unpack_data(parsed_payload, sizeof(parsed_payload), rx_frame, rx_len, &ack_head);
#endif
        if (payload_len == 0) {
            continue;
        }

        if (cfg->expected_cmd != 0) {
            if (ack_head.CMD != cfg->expected_cmd) {
                continue;
            }
        }

        if (cfg->check_first_payload != 0) {
            if (payload_len == 0 || parsed_payload[0] != cfg->expected_first_payload) {
                continue;
            }
        }

        if (cfg->check_route != 0) {
            if (ack_head.send != cfg->tx_head.recever || ack_head.recever != cfg->tx_head.send) {
                continue;
            }
        }

        result->rx_head = ack_head;
        result->rx_payload_len = payload_len;
        if (result->rx_payload != NULL && result->rx_payload_cap > 0) {
            uint16_t copy_len = payload_len;
            if (copy_len > result->rx_payload_cap) {
                copy_len = result->rx_payload_cap;
            }
            memcpy(result->rx_payload, parsed_payload, copy_len);
        }

        return CT_OK;
    }

    return CT_ERR;
}

CT_STATUS_T CT_handle(SendMessage send,ReceMessage rece,volatile uint8_t *Data,pack_head head)
{
    uint8_t tx_frame[266] = {0};
    uint8_t rx_frame[266] = {0};
    uint8_t rx_payload[255] = {0};
    uint8_t heart_payload = HEART;
    uint16_t tx_len;
    uint8_t retry;
    const uint8_t max_retry = 3;

    if (send == NULL || rece == NULL || Data == NULL) {
        return CT_ERR;
    }

    head.CMD = CMDHEART;
    tx_len = packet_data(tx_frame, sizeof(tx_frame), &head, &heart_payload, 1);
    if (tx_len == 0) {
        return CT_ERR;
    }

    for (retry = 0; retry < max_retry; retry++) {
        pack_head ack_head = {0};
        uint16_t rx_len;
        uint16_t payload_len;

        if (send(tx_frame, tx_len) != CT_OK) {
            continue;
        }

        rx_len = rece(rx_frame, sizeof(rx_frame));
        if (rx_len == 0 || rx_len > sizeof(rx_frame)) {
            continue;
        }

#if CTL_HEARTBEAT_USE_THREADSAFE_UNPACK
        {
            CT_UNPACK_CTX_T unpack_ctx;
            ct_unpack_ctx_init(&unpack_ctx);
            payload_len = Unpack_data_threadsafe(&unpack_ctx, rx_payload, sizeof(rx_payload), rx_frame, rx_len, &ack_head);
        }
#else
        payload_len = Unpack_data(rx_payload, sizeof(rx_payload), rx_frame, rx_len, &ack_head);
#endif
        if (payload_len == 0) {
            continue;
        }

        if (ack_head.CMD != CMDHEART || rx_payload[0] != HEART) {
            continue;
        }

        if (ack_head.send != head.recever || ack_head.recever != head.send) {
            continue;
        }

        Data[0] = rx_payload[0];
        return CT_OK;
    }

    return CT_ERR;

}