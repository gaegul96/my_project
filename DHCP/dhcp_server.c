#include "dhcp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_CLIENTS 100

typedef struct {
    uint8_t mac[6];
    uint32_t ip;
    time_t lease_expire;
    int allocated;
} client_lease_t;

client_lease_t leases[MAX_CLIENTS];
dhcp_config_t config;

// 클라이언트 MAC으로 기존 임대 찾기
client_lease_t* find_lease_by_mac(uint8_t *mac) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (leases[i].allocated && memcmp(leases[i].mac, mac, 6) == 0) {
            return &leases[i];
        }
    }
    return NULL;
}

// 새 IP 할당
client_lease_t* allocate_new_lease(uint8_t *mac) {
    // 먼저 빈 슬롯 찾기
    client_lease_t *free_slot = NULL;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!leases[i].allocated) {
            free_slot = &leases[i];
            break;
        }
    }

    if (!free_slot) {
        return NULL;
    }

    // IP 풀에서 사용 가능한 IP 찾기
    uint32_t start = ntohl(config.ip_pool_start);
    uint32_t end = ntohl(config.ip_pool_end);

    for (uint32_t ip = start; ip <= end; ip++) {
        uint32_t ip_net = htonl(ip);
        int in_use = 0;

        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (leases[i].allocated && leases[i].ip == ip_net) {
                in_use = 1;
                break;
            }
        }

        if (!in_use) {
            memcpy(free_slot->mac, mac, 6);
            free_slot->ip = ip_net;
            free_slot->lease_expire = time(NULL) + ntohl(config.lease_time);
            free_slot->allocated = 1;
            return free_slot;
        }
    }

    return NULL;
}

// DHCP OFFER 전송
void send_dhcp_offer(SOCKET sock, dhcp_packet_t *request, struct sockaddr_in *client_addr) {
    dhcp_packet_t offer;
    memset(&offer, 0, sizeof(offer));

    // 기존 임대 또는 새 임대 할당
    client_lease_t *lease = find_lease_by_mac(request->chaddr);
    if (!lease) {
        lease = allocate_new_lease(request->chaddr);
    }

    if (!lease) {
        printf("No available IP addresses\n");
        return;
    }

    offer.op = 2; // BOOTREPLY
    offer.htype = 1;
    offer.hlen = 6;
    offer.xid = request->xid;
    offer.yiaddr = lease->ip;
    offer.siaddr = config.server_ip;
    memcpy(offer.chaddr, request->chaddr, 16);
    offer.magic = htonl(0x63825363);

    // 옵션 추가
    int offset = 0;
    uint8_t msg_type = DHCP_OFFER;
    add_option(offer.options, &offset, DHCP_OPTION_MSG_TYPE, 1, &msg_type);
    add_option(offer.options, &offset, DHCP_OPTION_SERVER_ID, 4, (uint8_t*)&config.server_ip);
    add_option(offer.options, &offset, DHCP_OPTION_LEASE_TIME, 4, (uint8_t*)&config.lease_time);
    add_option(offer.options, &offset, DHCP_OPTION_SUBNET_MASK, 4, (uint8_t*)&config.subnet_mask);
    add_option(offer.options, &offset, DHCP_OPTION_ROUTER, 4, (uint8_t*)&config.router);
    add_option(offer.options, &offset, DHCP_OPTION_DNS, 4, (uint8_t*)&config.dns);
    offer.options[offset] = DHCP_OPTION_END;

    printf("Sending DHCP OFFER\n");
    print_packet(&offer);

    sendto(sock, (const char*)&offer, sizeof(offer), 0, (struct sockaddr*)client_addr, sizeof(*client_addr));
}

// DHCP ACK 전송
void send_dhcp_ack(SOCKET sock, dhcp_packet_t *request, struct sockaddr_in *client_addr) {
    dhcp_packet_t ack;
    memset(&ack, 0, sizeof(ack));

    client_lease_t *lease = find_lease_by_mac(request->chaddr);
    if (!lease) {
        printf("No lease found for client\n");
        return;
    }

    // 임대 갱신
    lease->lease_expire = time(NULL) + ntohl(config.lease_time);

    ack.op = 2; // BOOTREPLY
    ack.htype = 1;
    ack.hlen = 6;
    ack.xid = request->xid;
    ack.yiaddr = lease->ip;
    ack.siaddr = config.server_ip;
    memcpy(ack.chaddr, request->chaddr, 16);
    ack.magic = htonl(0x63825363);

    // 옵션 추가
    int offset = 0;
    uint8_t msg_type = DHCP_ACK;
    add_option(ack.options, &offset, DHCP_OPTION_MSG_TYPE, 1, &msg_type);
    add_option(ack.options, &offset, DHCP_OPTION_SERVER_ID, 4, (uint8_t*)&config.server_ip);
    add_option(ack.options, &offset, DHCP_OPTION_LEASE_TIME, 4, (uint8_t*)&config.lease_time);
    add_option(ack.options, &offset, DHCP_OPTION_SUBNET_MASK, 4, (uint8_t*)&config.subnet_mask);
    add_option(ack.options, &offset, DHCP_OPTION_ROUTER, 4, (uint8_t*)&config.router);
    add_option(ack.options, &offset, DHCP_OPTION_DNS, 4, (uint8_t*)&config.dns);
    ack.options[offset] = DHCP_OPTION_END;

    printf("Sending DHCP ACK\n");
    print_packet(&ack);

    sendto(sock, (const char*)&ack, sizeof(ack), 0, (struct sockaddr*)client_addr, sizeof(*client_addr));
}

int main() {
    SOCKET sock;
    struct sockaddr_in server_addr, client_addr;
    int client_addr_len = sizeof(client_addr);
    dhcp_packet_t packet;

#ifdef _WIN32
    // Windows Winsock 초기화
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 1;
    }
#endif

    // 설정 초기화
    config.server_ip = ip_to_int("192.168.1.1");
    config.subnet_mask = ip_to_int("255.255.255.0");
    config.router = ip_to_int("192.168.1.1");
    config.dns = ip_to_int("8.8.8.8");
    config.ip_pool_start = ip_to_int("192.168.1.100");
    config.ip_pool_end = ip_to_int("192.168.1.200");
    config.lease_time = htonl(3600); // 1시간

    memset(leases, 0, sizeof(leases));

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

    // 서버 주소 설정
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(DHCP_SERVER_PORT);

    // 바인드
    if (bind(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        fprintf(stderr, "bind failed: %d\n", WSAGetLastError());
        closesocket(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    printf("DHCP Server started on port %d\n", DHCP_SERVER_PORT);
    printf("IP Pool: 192.168.1.100 - 192.168.1.200\n");
    printf("Lease Time: 3600 seconds\n\n");

    // 메인 루프
    while (1) {
        int recv_len = recvfrom(sock, (char*)&packet, sizeof(packet), 0,
                                    (struct sockaddr*)&client_addr, &client_addr_len);

        if (recv_len == SOCKET_ERROR) {
            fprintf(stderr, "recvfrom failed: %d\n", WSAGetLastError());
            continue;
        }

        printf("Received packet from %s:%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
        print_packet(&packet);

        uint8_t msg_type = get_message_type(&packet);

        // 브로드캐스트 주소로 응답 설정
        client_addr.sin_port = htons(DHCP_CLIENT_PORT);
        client_addr.sin_addr.s_addr = INADDR_BROADCAST;

        switch (msg_type) {
            case DHCP_DISCOVER:
                printf("Processing DHCP DISCOVER\n");
                send_dhcp_offer(sock, &packet, &client_addr);
                break;

            case DHCP_REQUEST:
                printf("Processing DHCP REQUEST\n");
                send_dhcp_ack(sock, &packet, &client_addr);
                break;

            case DHCP_RELEASE:
                printf("Processing DHCP RELEASE\n");
                // 임대 해제
                client_lease_t *lease = find_lease_by_mac(packet.chaddr);
                if (lease) {
                    lease->allocated = 0;
                    printf("Lease released\n");
                }
                break;

            default:
                printf("Unknown DHCP message type: %d\n", msg_type);
                break;
        }
    }

    closesocket(sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
