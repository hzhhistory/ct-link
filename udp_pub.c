#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "om.h"
#include "om_msg.h"
#include "ctl_proto.h"
#include "ctl_packet.h"
#include "ctl_msg.h"
#define UDP_PORT 8888
#define DEST_IP "127.0.0.1"

int main() {
    pack_head head = {
        .CMD = CMDLF,
        .recever = 0x01,
        .send = 0x02
    };
    uint8_t buffer[30] = {0};
    uint8_t data[10] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A};
    uint16_t len = packet_data(buffer, sizeof(buffer), &head, data, sizeof(data) / sizeof(data[0]));


    printf("Length of packet_data: %u\n", len);

    printf("Buffer content after packet_data:\n");
    for (int i = 0; i < len; i++) {
        printf("0x%.2x ", buffer[i]);
    }
    printf("\n");

    CT_PUB_HEAD_T pub_head={
      .topic_len=30,
      .topic_name="udp_data" 
    };
    CT_MESSAGE_TYPE_T *ct_message = ct_message_init_ex(&pub_head, CT_MESSAGE_ROLE_PUBLISH);
 
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }
    printf("UDP socket created successfully\n");

    // Setup destination address
    struct sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(UDP_PORT);
    dest_addr.sin_addr.s_addr = inet_addr(DEST_IP);
    printf("Destination address setup successfully\n");


    while (1) {
        printf("Starting loop iteration\n");

     
         ct_message_pub(ct_message,buffer,len);


        // Send via UDP
        int sendto_result = sendto(sockfd, buffer, len, 0, (const struct sockaddr*)&dest_addr, sizeof(dest_addr));
        if (sendto_result < 0) {
            perror("sendto failed");
        } else {
            printf("Sent via UDP: %d bytes\n", sendto_result);
        }

        // Print buffer content
        printf("Sent buffer content:\n");
        for (int i = 0; i < len; i++) {
            printf("0x%.2x ", buffer[i]);
        }
        printf("\n");

        printf("Ending loop iteration\n");
        fflush(stdout);  // 强制刷新输出缓冲区
        sleep(1);
    }

    close(sockfd);
    return 0;
}
