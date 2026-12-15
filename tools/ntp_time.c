// Asks an NTP server (default: time.nrc.ca, National Research Council Canada) for the
// current UTC time and prints it with this computer's clock offset.
//
// Usage: ntp_time [server]

#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <netdb.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

// Seconds between 1900-01-01 (NTP's start) and 1970-01-01 (Unix's start).
#define NTP_TO_UNIX 2208988800UL

// Returns the local clock as Unix seconds with a fraction.
static double now_unix(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

// Reads an 8-byte NTP timestamp (32-bit seconds + 32-bit fraction, big-endian) as Unix seconds.
static double ntp_to_unix(const uint8_t *p) {
    uint32_t sec, frac;
    memcpy(&sec, p, 4);
    memcpy(&frac, p + 4, 4);
    return (double)(ntohl(sec) - NTP_TO_UNIX) + ntohl(frac) / 4294967296.0;
}

// Sends one NTP request and prints the server time and the local clock offset.
int main(int argc, char **argv) {
    const char *server = argc > 1 ? argv[1] : "time.nrc.ca";

    // Look up the server's address (UDP, port 123).
    struct addrinfo hints = {0}, *addr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(server, "123", &hints, &addr) != 0) {
        fprintf(stderr, "cannot resolve %s\n", server);
        return 1;
    }

    int sock = socket(addr->ai_family, addr->ai_socktype, addr->ai_protocol);
    struct timeval timeout = {3, 0};   // give up after 3 s without an answer
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    // Request: 48 bytes, first byte 0x1B = version 3, mode 3 (client). The rest is zero.
    uint8_t packet[48] = {0x1B};

    double t1 = now_unix();                                    // we send
    sendto(sock, packet, sizeof(packet), 0, addr->ai_addr, addr->ai_addrlen);
    ssize_t n = recv(sock, packet, sizeof(packet), 0);
    double t4 = now_unix();                                    // we receive
    close(sock);
    freeaddrinfo(addr);

    if (n < 48) {
        fprintf(stderr, "no answer from %s\n", server);
        return 1;
    }

    double t2 = ntp_to_unix(packet + 32);   // server received our request
    double t3 = ntp_to_unix(packet + 40);   // server sent its answer

    // Standard NTP formula: how far the server's clock is ahead of ours,
    // assuming the network delay is the same in both directions.
    double offset = ((t2 - t1) + (t3 - t4)) / 2.0;
    double delay  = (t4 - t1) - (t3 - t2);

    time_t sec = (time_t)t3;
    struct tm utc;
    gmtime_r(&sec, &utc);

    printf("server:       %s\n", server);
    printf("server UTC:   %04d-%02d-%02d %02d:%02d:%02d.%03d\n",
           utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday,
           utc.tm_hour, utc.tm_min, utc.tm_sec, (int)((t3 - (double)sec) * 1000));
    printf("your clock:   %+.3f s %s\n", -offset, offset > 0 ? "(behind)" : "(ahead)");
    printf("round trip:   %.1f ms\n", delay * 1000);
    return 0;
}
