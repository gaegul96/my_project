#include "ip_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
    sqlite3 *db;
    char device_key[64];
    char user_name[64];
    int success_count = 0;
    int fail_count = 0;

#ifdef _WIN32
    // Windows 콘솔 UTF-8 설정
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    printf("=== 테스트 데이터 생성 시작 ===\n");
    printf("선생님 100명 데이터 생성 중...\n\n");

    // SQLite 연결
    db = db_connect();
    if (!db) {
        fprintf(stderr, "데이터베이스 연결 실패\n");
        return 1;
    }

    // 테이블 초기화
    if (!db_init_table(db)) {
        db_disconnect(db);
        return 1;
    }

    // 100명의 선생님 데이터 생성
    for (int i = 1; i <= 100; i++) {
        // 디바이스 키 생성: TEACHER001 ~ TEACHER100
        snprintf(device_key, sizeof(device_key), "TEACHER%03d", i);

        // 사용자 이름 생성: 선생님01 ~ 선생님100
        snprintf(user_name, sizeof(user_name), "선생님%02d", i);

        // IP 할당
        char *ip = allocate_ip(db, device_key, USER_TYPE_TEACHER, user_name);

        if (ip != NULL) {
            success_count++;
            if (i % 10 == 0) {
                printf("진행: %d/100 완료\n", i);
            }
        } else {
            fail_count++;
            printf("실패: %s\n", device_key);
        }
    }

    printf("\n=== 데이터 생성 완료 ===\n");
    printf("성공: %d개\n", success_count);
    printf("실패: %d개\n", fail_count);
    printf("========================\n\n");

    // 통계 출력
    show_statistics(db);

    db_disconnect(db);
    return 0;
}
