#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#include "ctl_packet.h"
#include "ctl_parser.h"
#include "ctl_proto.h"

static speed_t parse_baud(int baud)
{
    switch (baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        default: return B115200;
    }
}

static int serial_open(const char *dev, int baud)
{
    struct termios tty;
    int fd = open(dev, O_RDWR | O_NOCTTY);
    speed_t spd = parse_baud(baud);

    if (fd < 0) {
        perror("open serial");
        return -1;
    }
    if (tcgetattr(fd, &tty) != 0) {
        perror("tcgetattr");
        close(fd);
        return -1;
    }

    cfsetospeed(&tty, spd);
    cfsetispeed(&tty, spd);
    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_iflag = 0;
    tty.c_oflag = 0;
    tty.c_lflag = 0;
    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 1;
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | PARODD | CSTOPB | CRTSCTS);

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        perror("tcsetattr");
        close(fd);
        return -1;
    }
    return fd;
}

static int read_exact(int fd, uint8_t *buf, uint16_t need)
{
    uint16_t got = 0;
    while (got < need) {
        ssize_t n = read(fd, buf + got, (size_t)(need - got));
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (n == 0) {
            continue;
        }
        got = (uint16_t)(got + (uint16_t)n);
    }
    return 0;
}

static int recv_one_frame(int fd, uint8_t *frame, uint16_t cap, uint16_t *out_len)
{
    uint8_t b = 0;
    uint8_t hdr[3];
    uint16_t payload_len;
    uint16_t total_len;

    if (frame == NULL || out_len == NULL || cap < 11) {
        return -1;
    }

    do {
        if (read_exact(fd, &b, 1) != 0) {
            return -1;
        }
    } while (b != SOF_head);

    hdr[0] = b;
    if (read_exact(fd, &hdr[1], 2) != 0) {
        return -1;
    }

    payload_len = hdr[2];
    total_len = (uint16_t)(11 + payload_len);
    if (total_len > cap) {
        return -1;
    }

    frame[0] = hdr[0];
    frame[1] = hdr[1];
    frame[2] = hdr[2];
    if (read_exact(fd, frame + 3, (uint16_t)(total_len - 3)) != 0) {
        return -1;
    }

    *out_len = total_len;
    return 0;
}

static void run_tx(int fd)
{
    uint8_t frame[64];
    uint8_t payload[4] = {0};
    pack_head head = {CMDLF, 0x01, 0x02};
    uint16_t frame_len;
    uint32_t seq = 0;

    for (;;) {
        payload[0] = (uint8_t)(seq & 0xFFu);
        payload[1] = (uint8_t)((seq >> 8) & 0xFFu);
        payload[2] = 0xAA;
        payload[3] = 0x55;

        frame_len = packet_data(frame, sizeof(frame), &head, payload, sizeof(payload));
        if (frame_len == 0) {
            printf("packet_data failed\n");
            usleep(200000);
            continue;
        }
        {
            uint16_t sent = 0;
            while (sent < frame_len) {
                ssize_t w = write(fd, frame + sent, (size_t)(frame_len - sent));
                if (w < 0) {
                    if (errno == EINTR) {
                        continue;
                    }
                    perror("serial write");
                    break;
                }
                if (w == 0) {
                    continue;
                }
                sent = (uint16_t)(sent + (uint16_t)w);
            }
            if (sent == frame_len) {
            printf("[TX] seq=%u len=%u\n", seq, frame_len);
            }
        }
        seq++;
        usleep(500000);
    }
}

static void run_rx(int fd)
{
    uint8_t frame[512];
    uint8_t payload[255];
    pack_head head = {0};
    CT_UNPACK_CTX_T ctx;
    uint16_t frame_len;
    uint16_t payload_len;
    ct_unpack_ctx_init(&ctx);

    for (;;) {
        if (recv_one_frame(fd, frame, sizeof(frame), &frame_len) != 0) {
            perror("serial recv frame");
            continue;
        }
        ct_unpack_ctx_reset(&ctx);
        payload_len = Unpack_data_threadsafe(&ctx, payload, sizeof(payload), frame, frame_len, &head);
        if (payload_len == 0) {
            printf("[RX] invalid frame len=%u\n", frame_len);
            continue;
        }
        printf("[RX] cmd=0x%02X send=0x%02X recv=0x%02X payload_len=%u\n",
               head.CMD, head.send, head.recever, payload_len);
    }
}

int main(int argc, char **argv)
{
    int fd;
    int baud;
    if (argc < 4) {
        printf("Usage:\n");
        printf("  %s tx <serial_dev> <baud>\n", argv[0]);
        printf("  %s rx <serial_dev> <baud>\n", argv[0]);
        return 1;
    }

    baud = atoi(argv[3]);
    fd = serial_open(argv[2], baud);
    if (fd < 0) {
        return 1;
    }

    if (strcmp(argv[1], "tx") == 0) {
        run_tx(fd);
    } else if (strcmp(argv[1], "rx") == 0) {
        run_rx(fd);
    } else {
        printf("Invalid mode: %s\n", argv[1]);
    }

    close(fd);
    return 0;
}
