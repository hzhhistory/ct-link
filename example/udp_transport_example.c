#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ctl_packet.h"
#include "ctl_parser.h"
#include "ctl_proto.h"

static void run_tx(const char *ip, uint16_t port)
{
    int sockfd;
    struct sockaddr_in dst;
    pack_head head = {CMDLF, 0x01, 0x02};
    uint8_t payload[6] = {0};
    uint8_t frame[64] = {0};
    uint16_t frame_len;
    uint32_t seq = 0;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return;
    }

    memset(&dst, 0, sizeof(dst));
    dst.sin_family = AF_INET;
    dst.sin_port = htons(port);
    dst.sin_addr.s_addr = inet_addr(ip);

    for (;;) {
        payload[0] = (uint8_t)(seq & 0xFFu);
        payload[1] = (uint8_t)((seq >> 8) & 0xFFu);
        payload[2] = (uint8_t)((seq >> 16) & 0xFFu);
        payload[3] = (uint8_t)((seq >> 24) & 0xFFu);
        payload[4] = 0x11;
        payload[5] = 0x22;

        frame_len = packet_data(frame, sizeof(frame), &head, payload, sizeof(payload));
        if (frame_len == 0) {
            printf("packet_data failed\n");
            usleep(200000);
            continue;
        }

        if (sendto(sockfd, frame, frame_len, 0, (const struct sockaddr *)&dst, sizeof(dst)) < 0) {
            perror("sendto");
        } else {
            printf("[TX] seq=%u bytes=%u -> %s:%u\n", seq, frame_len, ip, port);
        }
        seq++;
        usleep(500000);
    }
}

static void run_rx(uint16_t port)
{
    int sockfd;
    ssize_t nread;
    struct sockaddr_in addr;
    struct sockaddr_in src;
    socklen_t src_len = sizeof(src);
    uint8_t recv_buf[512];
    uint8_t payload[255];
    uint16_t n;
    uint16_t payload_len;
    pack_head head = {0};
    CT_UNPACK_CTX_T ctx;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(sockfd, (const struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(sockfd);
        return;
    }

    ct_unpack_ctx_init(&ctx);
    for (;;) {
        nread = recvfrom(sockfd, recv_buf, sizeof(recv_buf), 0, (struct sockaddr *)&src, &src_len);
        if (nread < 0) {
            perror("recvfrom");
            continue;
        }
        if (nread == 0 || nread > (ssize_t)sizeof(recv_buf)) {
            continue;
        }
        n = (uint16_t)nread;
        ct_unpack_ctx_reset(&ctx);
        payload_len = Unpack_data_threadsafe(&ctx, payload, sizeof(payload), recv_buf, n, &head);
        if (payload_len == 0) {
            printf("[RX] invalid packet bytes=%u\n", n);
            continue;
        }
        printf("[RX] from %s:%u cmd=0x%02X send=0x%02X recv=0x%02X payload_len=%u\n",
               inet_ntoa(src.sin_addr),
               (unsigned int)ntohs(src.sin_port),
               head.CMD,
               head.send,
               head.recever,
               payload_len);
    }
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        printf("Usage:\n");
        printf("  %s tx <dst_ip> <dst_port>\n", argv[0]);
        printf("  %s rx <listen_port>\n", argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "tx") == 0) {
        if (argc < 4) {
            printf("tx mode requires <dst_ip> <dst_port>\n");
            return 1;
        }
        run_tx(argv[2], (uint16_t)atoi(argv[3]));
    } else if (strcmp(argv[1], "rx") == 0) {
        run_rx((uint16_t)atoi(argv[2]));
    } else {
        printf("Invalid mode: %s\n", argv[1]);
        return 1;
    }

    return 0;
}
