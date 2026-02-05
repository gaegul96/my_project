#ifndef DHCP_H
#define DHCP_H

#include <stdint.h>

// Windows Winsock 헤더
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    #define INET_ADDRSTRLEN 16
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
#endif

// DHCP 메시지 타입
#define DHCP_DISCOVER   1
#define DHCP_OFFER      2
#define DHCP_REQUEST    3
#define DHCP_DECLINE    4
#define DHCP_ACK        5
#define DHCP_NAK        6
#define DHCP_RELEASE    7
#define DHCP_INFORM     8

// DHCP 옵션 코드
#define DHCP_OPTION_SUBNET_MASK     1
#define DHCP_OPTION_ROUTER          3
#define DHCP_OPTION_DNS             6
#define DHCP_OPTION_REQUESTED_IP    50
#define DHCP_OPTION_LEASE_TIME      51
#define DHCP_OPTION_MSG_TYPE        53
#define DHCP_OPTION_SERVER_ID       54
#define DHCP_OPTION_PARAM_LIST      55
#define DHCP_OPTION_END             255

// DHCP 포트
#define DHCP_SERVER_PORT    67
#define DHCP_CLIENT_PORT    68

// DHCP 패킷 구조체
typedef struct {
    uint8_t op;           // 메시지 타입 (1=요청, 2=응답)
    uint8_t htype;        // 하드웨어 타입 (1=이더넷)
    uint8_t hlen;         // 하드웨어 주소 길이
    uint8_t hops;         // 홉 수
    uint32_t xid;         // 트랜잭션 ID
    uint16_t secs;        // 초
    uint16_t flags;       // 플래그
    uint32_t ciaddr;      // 클라이언트 IP 주소
    uint32_t yiaddr;      // 'your' (클라이언트) IP 주소
    uint32_t siaddr;      // 서버 IP 주소
    uint32_t giaddr;      // 게이트웨이 IP 주소
    uint8_t chaddr[16];   // 클라이언트 하드웨어 주소
    uint8_t sname[64];    // 서버 호스트명
    uint8_t file[128];    // 부트 파일명
    uint32_t magic;       // 매직 쿠키 (0x63825363)
    uint8_t options[312]; // 옵션
} dhcp_packet_t;

// DHCP 서버 설정
typedef struct {
    uint32_t server_ip;
    uint32_t subnet_mask;
    uint32_t router;
    uint32_t dns;
    uint32_t ip_pool_start;
    uint32_t ip_pool_end;
    uint32_t lease_time;
} dhcp_config_t;

// 함수 선언
void print_packet(dhcp_packet_t *packet);
uint32_t ip_to_int(const char *ip);
void int_to_ip(uint32_t ip, char *buffer);
void add_option(uint8_t *options, int *offset, uint8_t code, uint8_t len, uint8_t *data);
uint8_t get_message_type(dhcp_packet_t *packet);

#endif // DHCP_H
