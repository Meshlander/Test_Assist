// Minimal WebSocket Server in Pure C (no external libraries)
// Handles: TCP socket, HTTP handshake, SHA-1 + Base64, WebSocket echo
// Platform: Windows (can be ported to Linux)

#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define GUID "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"

// Base64 encoding table
static const char b64_table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

char *base64_encode(const unsigned char *src, size_t len) {
    char *out, *pos;
    size_t olen = 4 * ((len + 2) / 3);
    out = (char *)malloc(olen + 1);
    if (!out) return NULL;
    pos = out;
    for (size_t i = 0; i < len; i += 3) {
        int val = (src[i] << 16) + ((i + 1 < len ? src[i+1] : 0) << 8) + (i + 2 < len ? src[i+2] : 0);
        *pos++ = b64_table[(val >> 18) & 63];
        *pos++ = b64_table[(val >> 12) & 63];
        *pos++ = (i + 1 < len) ? b64_table[(val >> 6) & 63] : '=';
        *pos++ = (i + 2 < len) ? b64_table[val & 63] : '=';
    }
    *pos = '\0';
    return out;
}

// Tiny SHA-1 implementation from https://gist.github.com/josephernest/7e91f1c7794c25f220f7
#include "sha1.c"  // Place SHA-1 implementation in same dir as "sha1.h" and "sha1.c"

void perform_handshake(SOCKET client, const char *req) {
    char key[256] = {0}, response[1024];
    const char *k = strstr(req, "Sec-WebSocket-Key:");
    if (k) {
        sscanf(k, "Sec-WebSocket-Key: %255s", key);
    }

    char concat[256];
    snprintf(concat, sizeof(concat), "%s%s", key, GUID);

    //uint8_t sha1_hash[20];
    //sha1((unsigned char*)concat, strlen(concat), sha1_hash); // !!!!!!!!!!!!!!!!!!

	char sha1_hash[20];
	SHA1(sha1_hash, concat, (uint32_t)strlen(concat));

	char *b64 = base64_encode((const unsigned char *)sha1_hash, 20);
    //char *b64 = base64_encode(sha1_hash, 20);

    sprintf(response,
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: %s\r\n\r\n",
        b64);

    send(client, response, strlen(response), 0);
    free(b64);
}

void parse_frame(char *in, int in_len, char *out, int *out_len) {
    int payload_len = in[1] & 0x7F;
    char mask[4];
    memcpy(mask, &in[2], 4);
    char *data = &in[6];
    for (int i = 0; i < payload_len; i++) {
        out[i] = data[i] ^ mask[i % 4];
    }
    *out_len = payload_len;
}

void build_frame(const char *msg, char *frame, int *frame_len) {
    int len = strlen(msg);
    frame[0] = 0x81;  // FIN + text
    frame[1] = len;
    memcpy(&frame[2], msg, len);
    *frame_len = len + 2;
}

//int main() {
//    WSADATA wsa;
//    SOCKET s, new_socket;
//    struct sockaddr_in server, client;
//    int c = sizeof(struct sockaddr_in);
//
//    WSAStartup(MAKEWORD(2,2), &wsa);
//    s = socket(AF_INET, SOCK_STREAM, 0);
//    server.sin_family = AF_INET;
//    server.sin_addr.s_addr = INADDR_ANY;
//    server.sin_port = htons(PORT);
//    bind(s, (struct sockaddr*)&server, sizeof(server));
//    listen(s, 3);
//    printf("Server listening on port %d\n", PORT);
//
//    while ((new_socket = accept(s, (struct sockaddr *)&client, &c)) != INVALID_SOCKET) {
//        char buffer[2048] = {0};
//        recv(new_socket, buffer, sizeof(buffer), 0);
//        if (strstr(buffer, "Upgrade: websocket")) {
//            perform_handshake(new_socket, buffer);
//            while (1) {
//                char recv_buf[2048] = {0}, out[2048] = {0};
//                int out_len;
//                int r = recv(new_socket, recv_buf, sizeof(recv_buf), 0);
//                if (r <= 0) break;
//                parse_frame(recv_buf, r, out, &out_len);
//                out[out_len] = 0;
//                printf("Client says: %s\n", out);
//                char frame[2048];
//                int frame_len;
//                build_frame(out, frame, &frame_len);
//                send(new_socket, frame, frame_len, 0);
//            }
//        }
//        closesocket(new_socket);
//    }
//
//    WSACleanup();
//    return 0;
//}
