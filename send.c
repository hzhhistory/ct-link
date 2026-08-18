/*
 * @Date: 2025-04-29 16:35:23
 * @LastEditors: zhenghaoHeng
 * @LastEditTime: 2025-05-23 16:34:06
 * @FilePath: /ct-link/send.c
 * @Describe: 
 */
#include<stdio.h>
#include"ctl_proto.h"
#include"ctl_packet.h"
#include"luck_argee.h"
#include"om.h"
int main()
{
    // pack_head head={
    //     .CMD=CMDLF,
    //     .recever=0x01,
    //     .send=0x02
    // };
    // uint8_t buffer[]={0x01,0x02,0x03,0x04,0x05};
    // uint8_t pack[200];

    // uint16_t len=packet_data(
    //     pack,
    //     &head,
    //     buffer,
    //     sizeof(buffer)/sizeof(buffer[0])
    //     );
    //     for (uint16_t i = 0; i < len; i++) {
    //         printf("0x%02X,", pack[i]); 
    //     }
   

    pack_head head={
        .CMD=CMDLF,
        .recever=0x01,
        .send=0x02
    };
    uint8_t buffer[20]={0};
    uint16_t len= der_send( buffer,&head,10);
    for(int i=0;i<len;i++)
    {
        printf("0x%02X,",buffer[i]);
    }
    return 0;
}