/*
 * @Date: 2025-04-29 16:35:23
 * @LastEditors: zhenghaoHeng
 * @LastEditTime: 2025-05-09 18:22:08
 * @FilePath: /ct-link/receve.c
 * @Describe: 
 */
#include<stdio.h>
#include"ctl_proto.h"
#include"ctl_packet.h"
#include"ctl_parser.h"

int main()
{
    uint8_t buffer[]={0xAF,0x01,0x01,0x01,0x03,0x02,0x01,0x0A,0xE8,0x8E,0x0B,0xAD};
    uint8_t pack[200];
    pack_head head={0};
    CT_UNPACK_CTX_T unpack_ctx;

    ct_unpack_ctx_init(&unpack_ctx);

    uint16_t len = Unpack_data_threadsafe(&unpack_ctx, pack, sizeof(pack), buffer, sizeof(buffer)/sizeof(buffer[0]), &head);
    for (uint16_t i = 0; i < len; i++) {
        printf("%d,", pack[i]); 
    }
    printf("\nCMD:%02x\n",head.CMD);
    printf("sender:%02x\n",head.send);
    printf("recever:%02x\n",head.recever);
 

    return 0;
}