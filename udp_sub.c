/*
 * @Date: 2025-05-23 16:05:41
 * @LastEditors: zhenghaoHeng
 * @LastEditTime: 2025-05-23 17:20:00
 * @FilePath: /one-message/examples/udp_sub.c
 * @Describe: 
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include"ctl_msg.h"
#include"ctl_proto.h"
#include"ctl_packet.h"
#include"ctl_parser.h"

#define UDP_PORT 8888

int main() {
    uint8_t pack[30];
    pack_head head={0};
    uint8_t buffer[30];
    CT_UNPACK_CTX_T unpack_ctx;
    ct_unpack_ctx_init(&unpack_ctx);

    // Create UDP socket
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }
    CT_PUB_HEAD_T pub_head=
    {   
        .topic_len=30,
       .topic_name="udp_data"
    };

    CT_MESSAGE_TYPE_T * ct_message = ct_message_init_ex(&pub_head, CT_MESSAGE_ROLE_SUBSCRIBE);
    // Bind socket
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(UDP_PORT);

    if (bind(sockfd, (const struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }


    uint8_t received_data[30];
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    while (1) {
        // Receive UDP message
        int n = recvfrom(sockfd, &received_data, sizeof(received_data)/sizeof(received_data[0]), 0,
                        (struct sockaddr*)&client_addr, &addr_len);
             
        
        if (n > 0) {
            // Publish received data to local topic
            if (ct_message_pub(ct_message, &received_data, (uint16_t)n) != CT_MESSAGE_OK) {
                continue;
            }

            if (ct_getmessage(ct_message, &pack) != CT_MESSAGE_OK) {
                continue;
            }

            uint16_t len = Unpack_data_threadsafe(&unpack_ctx, buffer, sizeof(buffer), pack, (uint16_t)n, &head);
            printf("len=%d\n",len);
            for (uint16_t i = 0; i < len; i++) {
                printf("0x%02x,", buffer[i]); 
            }
            printf("\nCMD:%02x\n",head.CMD);
            printf("sender:%02x\n",head.send);
            printf("recever:%02x\n",head.recever);
        }
    }


    close(sockfd);
    return 0;
}
