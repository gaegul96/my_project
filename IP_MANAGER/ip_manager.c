#include "ip_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// SQLite 연결
sqlite3* db_connect() {
    sqlite3 *db;
    int rc = sqlite3_open(DB_FILE, &db);

    if (rc != SQLITE_OK) {
        fprintf(stderr, "Cannot open database: %s\n", sqlite3_errmsg(db));
        sqlite3_close(db);
        return NULL;
    }

    return db;
}

// SQLite 연결 종료
void db_disconnect(sqlite3 *db) {
    if (db) {
        sqlite3_close(db);
    }
}

// 테이블 초기화
int db_init_table(sqlite3 *db) {
    char *err_msg = NULL;
    const char *create_table =
        "CREATE TABLE IF NOT EXISTS ip_assignments ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "device_key TEXT UNIQUE NOT NULL,"
        "user_type INTEGER NOT NULL,"
        "user_name TEXT NOT NULL,"
        "ip_address TEXT UNIQUE NOT NULL,"
        "assigned_date DATETIME DEFAULT CURRENT_TIMESTAMP"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_user_type ON ip_assignments(user_type);"
        "CREATE INDEX IF NOT EXISTS idx_ip ON ip_assignments(ip_address);";

    int rc = sqlite3_exec(db, create_table, 0, 0, &err_msg);

    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", err_msg);
        sqlite3_free(err_msg);
        return 0;
    }

    printf("Database initialized successfully.\n");
    return 1;
}

// IP 문자열을 정수로 변환
uint32_t ip_to_int(const char *ip) {
    unsigned int a, b, c, d;
    if (sscanf(ip, "%u.%u.%u.%u", &a, &b, &c, &d) != 4) {
        return 0;
    }
    return (a << 24) | (b << 16) | (c << 8) | d;
}

// 정수를 IP 문자열로 변환
void int_to_ip(uint32_t ip, char *buffer) {
    snprintf(buffer, 16, "%u.%u.%u.%u",
             (ip >> 24) & 0xFF,
             (ip >> 16) & 0xFF,
             (ip >> 8) & 0xFF,
             ip & 0xFF);
}

// IP가 범위 내에 있는지 확인
int is_ip_in_range(uint32_t ip, uint32_t base, uint32_t mask) {
    return (ip & mask) == (base & mask);
}

// 사용자 타입을 문자열로 변환
const char* user_type_to_string(int type) {
    switch(type) {
        case USER_TYPE_TEACHER: return "선생님";
        case USER_TYPE_STUDENT: return "학생";
        default: return "알 수 없음";
    }
}

// IP 할당
char* allocate_ip(sqlite3 *db, const char *device_key, int user_type, const char *user_name) {
    static char allocated_ip[16];
    sqlite3_stmt *stmt;
    char query[512];

    // 이미 할당된 IP가 있는지 확인
    snprintf(query, sizeof(query),
             "SELECT ip_address FROM ip_assignments WHERE device_key = ?");

    if (sqlite3_prepare_v2(db, query, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, device_key, -1, SQLITE_STATIC);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char *ip = sqlite3_column_text(stmt, 0);
            strcpy(allocated_ip, (const char*)ip);
            sqlite3_finalize(stmt);
            printf("\n이미 할당된 IP가 있습니다: %s\n", allocated_ip);
            return allocated_ip;
        }
        sqlite3_finalize(stmt);
    }

    // IP 범위 설정
    uint32_t ip_start, ip_end;
    if (user_type == USER_TYPE_TEACHER) {
        ip_start = ip_to_int(TEACHER_IP_START);
        ip_end = ip_to_int(TEACHER_IP_END);
    } else {
        ip_start = ip_to_int(STUDENT_IP_START);
        ip_end = ip_to_int(STUDENT_IP_END);
    }

    // 사용 가능한 IP 찾기
    for (uint32_t ip = ip_start; ip <= ip_end; ip++) {
        char ip_str[16];
        int_to_ip(ip, ip_str);

        // 이미 사용 중인지 확인
        snprintf(query, sizeof(query),
                 "SELECT COUNT(*) FROM ip_assignments WHERE ip_address = ?");

        if (sqlite3_prepare_v2(db, query, -1, &stmt, NULL) != SQLITE_OK) {
            continue;
        }

        sqlite3_bind_text(stmt, 1, ip_str, -1, SQLITE_STATIC);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            int count = sqlite3_column_int(stmt, 0);
            sqlite3_finalize(stmt);

            if (count == 0) {
                // 사용 가능한 IP 발견, DB에 등록
                snprintf(query, sizeof(query),
                         "INSERT INTO ip_assignments (device_key, user_type, user_name, ip_address) "
                         "VALUES (?, ?, ?, ?)");

                if (sqlite3_prepare_v2(db, query, -1, &stmt, NULL) == SQLITE_OK) {
                    sqlite3_bind_text(stmt, 1, device_key, -1, SQLITE_STATIC);
                    sqlite3_bind_int(stmt, 2, user_type);
                    sqlite3_bind_text(stmt, 3, user_name, -1, SQLITE_STATIC);
                    sqlite3_bind_text(stmt, 4, ip_str, -1, SQLITE_STATIC);

                    if (sqlite3_step(stmt) == SQLITE_DONE) {
                        strcpy(allocated_ip, ip_str);
                        printf("\n=== IP 할당 성공 ===\n");
                        printf("디바이스 키: %s\n", device_key);
                        printf("사용자 구분: %s\n", user_type_to_string(user_type));
                        printf("사용자 이름: %s\n", user_name);
                        printf("할당된 IP: %s\n", ip_str);
                        printf("===================\n");
                        sqlite3_finalize(stmt);
                        return allocated_ip;
                    }
                    sqlite3_finalize(stmt);
                }
            }
        } else {
            sqlite3_finalize(stmt);
        }
    }

    printf("\n사용 가능한 IP가 없습니다.\n");
    return NULL;
}

// 통계 정보 출력
int show_statistics(sqlite3 *db) {
    sqlite3_stmt *stmt;
    char query[512];

    printf("\n========== IP 사용 통계 ==========\n\n");

    // 선생님 통계
    printf("[ 선생님 대역: 10.10.0.0/16 ]\n");
    snprintf(query, sizeof(query),
             "SELECT COUNT(*) FROM ip_assignments WHERE user_type = ?");

    if (sqlite3_prepare_v2(db, query, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, USER_TYPE_TEACHER);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            int used = sqlite3_column_int(stmt, 0);
            int total = 65534; // /16 대역
            float percent = (used * 100.0) / total;

            printf("  전체 IP: %d\n", total);
            printf("  사용 중: %d\n", used);
            printf("  사용 가능: %d\n", total - used);
            printf("  사용률: %.2f%%\n", percent);
        }
        sqlite3_finalize(stmt);
    }

    // 학생 통계
    printf("\n[ 학생 대역: 100.100.0.0/16 ]\n");
    if (sqlite3_prepare_v2(db, query, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, USER_TYPE_STUDENT);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            int used = sqlite3_column_int(stmt, 0);
            int total = 65534; // /16 대역
            float percent = (used * 100.0) / total;

            printf("  전체 IP: %d\n", total);
            printf("  사용 중: %d\n", used);
            printf("  사용 가능: %d\n", total - used);
            printf("  사용률: %.2f%%\n", percent);
        }
        sqlite3_finalize(stmt);
    }

    // 전체 통계
    printf("\n[ 전체 ]\n");
    snprintf(query, sizeof(query), "SELECT COUNT(*) FROM ip_assignments");

    if (sqlite3_prepare_v2(db, query, -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            int total_used = sqlite3_column_int(stmt, 0);
            int total_available = 65534 * 2;
            float total_percent = (total_used * 100.0) / total_available;

            printf("  전체 IP: %d\n", total_available);
            printf("  사용 중: %d\n", total_used);
            printf("  사용 가능: %d\n", total_available - total_used);
            printf("  사용률: %.2f%%\n", total_percent);
        }
        sqlite3_finalize(stmt);
    }

    printf("\n==================================\n");
    return 1;
}

// 모든 할당 정보 출력
int show_all_assignments(sqlite3 *db) {
    sqlite3_stmt *stmt;
    char query[512];

    snprintf(query, sizeof(query),
             "SELECT device_key, user_type, user_name, ip_address, assigned_date "
             "FROM ip_assignments ORDER BY user_type, ip_address");

    if (sqlite3_prepare_v2(db, query, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "Query failed: %s\n", sqlite3_errmsg(db));
        return 0;
    }

    // 결과 개수 확인
    int has_rows = 0;
    printf("\n========== 할당된 IP 목록 ==========\n");
    printf("%-20s %-10s %-15s %-16s %s\n",
           "디바이스키", "사용자구분", "사용자명", "IP 주소", "할당일시");
    printf("------------------------------------------------------------------\n");

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        has_rows = 1;
        const unsigned char *device_key = sqlite3_column_text(stmt, 0);
        int user_type = sqlite3_column_int(stmt, 1);
        const unsigned char *user_name = sqlite3_column_text(stmt, 2);
        const unsigned char *ip_address = sqlite3_column_text(stmt, 3);
        const unsigned char *assigned_date = sqlite3_column_text(stmt, 4);

        printf("%-20s %-10s %-15s %-16s %s\n",
               device_key,
               user_type_to_string(user_type),
               user_name,
               ip_address,
               assigned_date);
    }

    if (!has_rows) {
        printf("\n할당된 IP가 없습니다.\n");
    } else {
        printf("------------------------------------------------------------------\n");
    }

    sqlite3_finalize(stmt);
    return 1;
}

// IP 해제
int release_ip(sqlite3 *db, const char *device_key) {
    sqlite3_stmt *stmt;
    char query[512];

    snprintf(query, sizeof(query),
             "DELETE FROM ip_assignments WHERE device_key = ?");

    if (sqlite3_prepare_v2(db, query, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "DELETE failed: %s\n", sqlite3_errmsg(db));
        return 0;
    }

    sqlite3_bind_text(stmt, 1, device_key, -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_DONE) {
        int changes = sqlite3_changes(db);
        sqlite3_finalize(stmt);

        if (changes > 0) {
            printf("\nIP 할당이 해제되었습니다.\n");
            return 1;
        } else {
            printf("\n해당 디바이스 키를 찾을 수 없습니다.\n");
            return 0;
        }
    }

    sqlite3_finalize(stmt);
    return 0;
}
