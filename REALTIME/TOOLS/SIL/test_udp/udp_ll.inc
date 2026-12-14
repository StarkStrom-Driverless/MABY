/*
 * NUR FÜR TESTS ohne vcan (z. B. CI oder Sandbox): ersetzt den SocketCAN-Treiber der
 * Linux-Emulation durch UDP auf localhost. Ein Datagramm = struct can_frame bzw.
 * struct canfd_frame, unverändert. Kanal n: empfängt auf BASE+n, sendet an BASE+100+n
 * (BASE = Umgebungsvariable MABY_UDP_CAN_BASE, Standard 29700).
 * Gegenstück: Maby.Xcp.Transport.UdpCan (WEBAPP/core/test/support).
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>

static int udp_can_base(void) {
    const char* s = getenv("MABY_UDP_CAN_BASE");
    return s ? atoi(s) : 29700;
}

static int udp_can_open(uint8_t channel) {
    struct sockaddr_in a = { .sin_family = AF_INET };
    int fd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);
    if (fd < 0) return -1;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons((uint16_t)(udp_can_base() + channel));
    if (bind(fd, (struct sockaddr*)&a, sizeof(a)) < 0) { close(fd); return -1; }
    return fd;
}

/* Kein connect(): ein verbundener UDP-Socket nähme nur Datagramme von genau einem Absender an. */
static ssize_t udp_can_send(int fd, uint8_t channel, const void* buf, size_t len) {
    struct sockaddr_in a = { .sin_family = AF_INET };
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons((uint16_t)(udp_can_base() + 100 + channel));
    return sendto(fd, buf, len, 0, (struct sockaddr*)&a, sizeof(a));
}
