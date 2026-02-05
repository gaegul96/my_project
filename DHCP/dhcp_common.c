#include "dhcp.h"
#include <stdio.h>
#include <string.h>

// IP 주소 문자열을 정수로 변환
uint32_t ip_to_int(const char *ip) {
    struct in_addr addr;
    inet_pton(AF_INET, ip, &addr);
    return addr.s_addr;
}

// 정수를 IP 주소 문자열로 변환
void int_to_ip(uint32_t ip, char *buffer) {
    struct in_addr addr;
    addr.s_addr = ip;
    inet_ntop(AF_INET, &addr, buffer, INET_ADDRSTRLEN);
}

// DHCP 옵션 추가
void add_option(uint8_t *options, int *offset, uint8_t code, uint8_t len, uint8_t *data) {
    options[(*offset)++] = code;
    options[(*offset)++] = len;
    memcpy(&options[*offset], data, len);
    *offset += len;
}

// DHCP 메시지 타입 추출
uint8_t get_message_type(dhcp_packet_t *packet) {
    int i = 0;
    while (i < 312) {
        if (packet->options[i] == DHCP_OPTION_END) {
            break;
        }
        if (packet->options[i] == DHCP_OPTION_MSG_TYPE) {
            return packet->options[i + 2];
        }
        i += 2 + packet->options[i + 1];
    }
    return 0;
}

// DHCP 패킷 출력
void print_packet(dhcp_packet_t *packet) {
    char ip_str[INET_ADDRSTRLEN];

    printf("=== DHCP Packet ===\n");
    printf("OP: %d\n", packet->op);
    printf("Transaction ID: 0x%08x\n", ntohl(packet->xid));

    int_to_ip(packet->ciaddr, ip_str);
    printf("Client IP: %s\n", ip_str);

    int_to_ip(packet->yiaddr, ip_str);
    printf("Your IP: %s\n", ip_str);

    int_to_ip(packet->siaddr, ip_str);
    printf("Server IP: %s\n", ip_str);

    printf("Client MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
           packet->chaddr[0], packet->chaddr[1], packet->chaddr[2],
           packet->chaddr[3], packet->chaddr[4], packet->chaddr[5]);

    uint8_t msg_type = get_message_type(packet);
    printf("Message Type: ");
    switch(msg_type) {
        case DHCP_DISCOVER: printf("DISCOVER\n"); break;
        case DHCP_OFFER: printf("OFFER\n"); break;
        case DHCP_REQUEST: printf("REQUEST\n"); break;
        case DHCP_ACK: printf("ACK\n"); break;
        case DHCP_NAK: printf("NAK\n"); break;
        case DHCP_RELEASE: printf("RELEASE\n"); break;
        default: printf("UNKNOWN (%d)\n", msg_type); break;
    }
    printf("==================\n\n");
}
