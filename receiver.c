#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>

#define PORT 9999
#define CHUNK 512
#define MAX_PKT 100000

char packets[MAX_PKT][CHUNK];
int pkt_len[MAX_PKT];
int received[MAX_PKT];

int main() {
    mkdir("packets", 0755);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(PORT)
    };
    bind(sock, (struct sockaddr*)&addr, sizeof(addr));

    printf("Listening on port %d...\n", PORT);
    printf("Packets saved to: ./packets/ (HEX format)\n\n");

    char buf[CHUNK + 12];
    int total = 0, count = 0, arrival = 0;

    while (1) {
        int n = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL);
        if (n < 12) continue;

        int seq = ntohl(*(int*)buf);
        int tot = ntohl(*(int*)(buf+4));
        int len = ntohl(*(int*)(buf+8));

        if (!received[seq]) {
            arrival++;

            // Lưu vào memory
            memcpy(packets[seq], buf + 12, len);
            pkt_len[seq] = len;
            received[seq] = 1;

            // Lưu file HEX
            char filename[64];
            sprintf(filename, "packets/%03d_%03d.txt", arrival, seq);

            FILE *f = fopen(filename, "w");
            for (int i = 0; i < len; i++) {
                fprintf(f, "%02X ", (unsigned char)buf[12 + i]);
                if ((i + 1) % 16 == 0) fprintf(f, "\n");
            }
            fprintf(f, "\n");
            fclose(f);

            count++;
            total = tot;

            printf("[%d/%d] Arrival:%d Seq:%d -> %s (%d bytes)\n",
                   count, total, arrival, seq, filename, len);
        }

        // Nhận đủ -> ráp file
        if (count == total && total > 0) {
            printf("\n=== Assembling ===\n");

            FILE *f = fopen("output.bin", "wb");
            for (int i = 0; i < total; i++) {
                fwrite(packets[i], 1, pkt_len[i], f);
            }
            fclose(f);

            printf("Done!\n");
            printf("  packets/*.txt  : tung packet dang HEX\n");
            printf("  output.bin     : file hoan chinh\n\n");

            // Reset
            memset(received, 0, sizeof(received));
            count = 0;
            total = 0;
            arrival = 0;
            printf("Waiting...\n\n");
        }
    }
    return 0;
}
