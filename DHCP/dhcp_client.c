#include "dhcp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 랜덤 MAC 주소 생성
void generate_random_mac(uint8_t *mac) {
    srand((unsigned int)time(NULL));
    for (int i = 0; i < 6; i++) {
        mac[i] = rand() % 256;
    }
    // 유니캐스트 MAC 주소로 설정
    mac[0] &= 0xFE;
}

// DHCP DISCOVER 전송
void send_dhcp_discover(SOCKET sock, uint32_t xid, uint8_t *mac) {
    dhcp_packet_t discover;
    memset(&discover, 0, sizeof(discover));

    discover.op = 1; // BOOTREQUEST
    discover.htype = 1; // Ethernet
    discover.hlen = 6;
    discover.xid = xid;
    discover.flags = htons(0x8000); // Broadcast flag
    memcpy(discover.chaddr, mac, 6);
    discover.magic = htonl(0x63825363);

    // 옵션 추가
    int offset = 0;
    uint8_t msg_type = DHCP_DISCOVER;
    add_option(discover.options, &offset, DHCP_OPTION_MSG_TYPE, 1, &msg_type);

    // 파라미터 요청 리스트
    uint8_t param_list[] = {
        DHCP_OPTION_SUBNET_MASK,
        DHCP_OPTION_ROUTER,
        DHCP_OPTION_DNS
    };
    add_option(discover.options, &offset, DHCP_OPTION_PARAM_LIST,
               sizeof(param_list), param_list);

    discover.options[offset] = DHCP_OPTION_END;

    printf("Sending DHCP DISCOVER\n");
    print_packet(&discover);

    struct sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(DHCP_SERVER_PORT);
    dest_addr.sin_addr.s_addr = INADDR_BROADCAST;

    sendto(sock, (const char*)&discover, sizeof(discover), 0,
           (struct sockaddr*)&dest_addr, sizeof(dest_addr));
}

// DHCP REQUEST 전송
void send_dhcp_request(SOCKET sock, dhcp_packet_t *offer, uint8_t *mac) {
    dhcp_packet_t request;
    memset(&request, 0, sizeof(request));

    request.op = 1; // BOOTREQUEST
    request.htype = 1;
    request.hlen = 6;
    request.xid = offer->xid;
    request.flags = htons(0x8000); // Broadcast flag
    memcpy(request.chaddr, mac, 6);
    request.magic = htonl(0x63825363);

    // 옵션 추가
    int offset = 0;
    uint8_t msg_type = DHCP_REQUEST;
    add_option(request.options, &offset, DHCP_OPTION_MSG_TYPE, 1, &msg_type);
    add_option(request.options, &offset, DHCP_OPTION_REQUESTED_IP, 4, (uint8_t*)&offer->yiaddr);
    add_option(request.options, &offset, DHCP_OPTION_SERVER_ID, 4, (uint8_t*)&offer->siaddr);
    request.options[offset] = DHCP_OPTION_END;

    printf("Sending DHCP REQUEST\n");
    print_packet(&request);

    struct sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(DHCP_SERVER_PORT);
    dest_addr.sin_addr.s_addr = INADDR_BROADCAST;

    sendto(sock, (const char*)&request, sizeof(request), 0,
           (struct sockaddr*)&dest_addr, sizeof(dest_addr));
}

// 옵션에서 값 추출
int get_option_value(dhcp_packet_t *packet, uint8_t option_code, uint8_t *buffer, int max_len) {
    int i = 0;
    while (i < 312) {
        if (packet->options[i] == DHCP_OPTION_END) {
            break;
        }
        if (packet->options[i] == option_code) {
            int len = packet->options[i + 1];
            if (len <= max_len) {
                memcpy(buffer, &packet->options[i + 2], len);
                return len;
            }
        }
        i += 2 + packet->options[i + 1];
    }
    return 0;
}

int main() {
    SOCKET sock;
    struct sockaddr_in client_addr, server_addr;
    int server_addr_len = sizeof(server_addr);
    dhcp_packet_t packet;
    uint8_t mac[6];
    uint32_t xid;

#ifdef _WIN32
    // Windows Winsock 초기화
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 1;
    }
#endif

    // MAC 주소 생성
    generate_random_mac(mac);
    printf("Client MAC: %02x:%02x:%02x:%02x:%02x:%02x\n\n",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    // 트랜잭션 ID 생성
    srand((unsigned int)time(NULL));
    xid = rand();

    // 소켓 생성
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        fprintf(stderr, "socket failed: %d\n", WSAGetLastError());
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    // SO_REUSEADDR 옵션 설정
    BOOL opt = TRUE;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    // SO_BROADCAST 옵션 설정
    setsockopt(sock, SOL_SOCKET, SO_BROADCAST, (const char*)&opt, sizeof(opt));

    // 타임아웃 설정 (5초)
    DWORD timeout = 5000; // milliseconds
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    // 클라이언트 주소 설정
    memset(&client_addr, 0, sizeof(client_addr));
    client_addr.sin_family = AF_INET;
    client_addr.sin_addr.s_addr = INADDR_ANY;
    client_addr.sin_port = htons(DHCP_CLIENT_PORT);

    // 바인드
    if (bind(sock, (struct sockaddr*)&client_addr, sizeof(client_addr)) == SOCKET_ERROR) {
        fprintf(stderr, "bind failed: %d\n", WSAGetLastError());
        closesocket(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    printf("Starting DHCP client...\n\n");

    // DHCP DISCOVER 전송
    send_dhcp_discover(sock, xid, mac);

    // DHCP OFFER 대기
    printf("Waiting for DHCP OFFER...\n");
    int recv_len = recvfrom(sock, (char*)&packet, sizeof(packet), 0,
                                (struct sockaddr*)&server_addr, &server_addr_len);

    if (recv_len == SOCKET_ERROR) {
        printf("Timeout waiting for DHCP OFFER (error: %d)\n", WSAGetLastError());
        closesocket(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (packet.xid != xid) {
        printf("Transaction ID mismatch\n");
        closesocket(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    uint8_t msg_type = get_message_type(&packet);
    if (msg_type != DHCP_OFFER) {
        printf("Expected DHCP OFFER, got message type %d\n", msg_type);
        closesocket(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    printf("Received DHCP OFFER\n");
    print_packet(&packet);

    // 제공된 IP 주소 저장
    uint32_t offered_ip = packet.yiaddr;
    char ip_str[INET_ADDRSTRLEN];
    int_to_ip(offered_ip, ip_str);
    printf("Offered IP: %s\n\n", ip_str);

    // DHCP REQUEST 전송
    send_dhcp_request(sock, &packet, mac);

    // DHCP ACK 대기
    printf("Waiting for DHCP ACK...\n");
    recv_len = recvfrom(sock, (char*)&packet, sizeof(packet), 0,
                        (struct sockaddr*)&server_addr, &server_addr_len);

    if (recv_len == SOCKET_ERROR) {
        printf("Timeout waiting for DHCP ACK (error: %d)\n", WSAGetLastError());
        closesocket(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (packet.xid != xid) {
        printf("Transaction ID mismatch\n");
        closesocket(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    msg_type = get_message_type(&packet);
    if (msg_type != DHCP_ACK) {
        printf("Expected DHCP ACK, got message type %d\n", msg_type);
        closesocket(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    printf("Received DHCP ACK\n");
    print_packet(&packet);

    // 설정 정보 추출 및 출력
    printf("\n=== Configuration Received ===\n");

    int_to_ip(packet.yiaddr, ip_str);
    printf("IP Address: %s\n", ip_str);

    uint8_t buffer[256];
    int len;

    len = get_option_value(&packet, DHCP_OPTION_SUBNET_MASK, buffer, sizeof(buffer));
    if (len == 4) {
        int_to_ip(*(uint32_t*)buffer, ip_str);
        printf("Subnet Mask: %s\n", ip_str);
    }

    len = get_option_value(&packet, DHCP_OPTION_ROUTER, buffer, sizeof(buffer));
    if (len == 4) {
        int_to_ip(*(uint32_t*)buffer, ip_str);
        printf("Router: %s\n", ip_str);
    }

    len = get_option_value(&packet, DHCP_OPTION_DNS, buffer, sizeof(buffer));
    if (len == 4) {
        int_to_ip(*(uint32_t*)buffer, ip_str);
        printf("DNS Server: %s\n", ip_str);
    }

    len = get_option_value(&packet, DHCP_OPTION_LEASE_TIME, buffer, sizeof(buffer));
    if (len == 4) {
        uint32_t lease_time = ntohl(*(uint32_t*)buffer);
        printf("Lease Time: %u seconds\n", lease_time);
    }

    printf("==============================\n");

    closesocket(sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
