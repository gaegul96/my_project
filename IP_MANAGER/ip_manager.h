#ifndef IP_MANAGER_H
#define IP_MANAGER_H

#include <stdint.h>
#include <sqlite3.h>

// 사용자 구분
#define USER_TYPE_TEACHER  1
#define USER_TYPE_STUDENT  2

// IP 대역 설정
#define TEACHER_IP_START   "10.10.0.1"
#define TEACHER_IP_END     "10.10.255.254"
#define TEACHER_IP_BASE    0x0A0A0000  // 10.10.0.0
#define TEACHER_IP_MASK    0xFFFF0000  // /16

#define STUDENT_IP_START   "100.100.0.1"
#define STUDENT_IP_END     "100.100.255.254"
#define STUDENT_IP_BASE    0x64640000  // 100.100.0.0
#define STUDENT_IP_MASK    0xFFFF0000  // /16

// 데이터베이스 설정
#define DB_FILE     "ip_management.db"

// 구조체 정의
typedef struct {
    char device_key[64];
    int user_type;  // 1: 선생님, 2: 학생
    char user_name[64];
    char ip_address[16];
    char assigned_date[32];
} ip_record_t;

typedef struct {
    int total_ips;
    int used_ips;
    int available_ips;
    float usage_percent;
} ip_stats_t;

// 함수 선언
sqlite3* db_connect();
void db_disconnect(sqlite3 *db);
int db_init_table(sqlite3 *db);

uint32_t ip_to_int(const char *ip);
void int_to_ip(uint32_t ip, char *buffer);
int is_ip_in_range(uint32_t ip, uint32_t base, uint32_t mask);

char* allocate_ip(sqlite3 *db, const char *device_key, int user_type, const char *user_name);
int show_statistics(sqlite3 *db);
int show_all_assignments(sqlite3 *db);
int release_ip(sqlite3 *db, const char *device_key);

const char* user_type_to_string(int type);

#endif // IP_MANAGER_H
