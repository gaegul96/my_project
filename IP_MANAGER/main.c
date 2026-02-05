#include "ip_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

void print_menu() {
    printf("\n========== IP 주소 관리 시스템 ==========\n");
    printf("1. IP 할당\n");
    printf("2. 사용 조회 (통계)\n");
    printf("3. 전체 할당 목록 보기\n");
    printf("4. IP 해제\n");
    printf("5. 종료\n");
    printf("=========================================\n");
    printf("선택: ");
}

void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int main() {
    sqlite3 *db;
    int choice;
    char device_key[64];
    char user_name[64];
    int user_type;

#ifdef _WIN32
    // Windows 콘솔 UTF-8 설정
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    printf("=== IP 주소 관리 시스템 시작 ===\n");

    // SQLite 연결
    db = db_connect();
    if (!db) {
        fprintf(stderr, "데이터베이스 연결 실패\n");
        return 1;
    }

    printf("데이터베이스 연결 성공 (SQLite)\n");

    // 테이블 초기화
    if (!db_init_table(db)) {
        db_disconnect(db);
        return 1;
    }

    // 메인 루프
    while (1) {
        print_menu();

        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("\n잘못된 입력입니다.\n");
            continue;
        }
        clear_input_buffer();

        switch (choice) {
            case 1: // IP 할당
                printf("\n=== IP 할당 ===\n");

                printf("디바이스 키: ");
                if (fgets(device_key, sizeof(device_key), stdin) == NULL) {
                    printf("입력 오류\n");
                    break;
                }
                device_key[strcspn(device_key, "\n")] = 0; // 개행 제거

                printf("사용자 구분 (1: 선생님, 2: 학생): ");
                if (scanf("%d", &user_type) != 1) {
                    clear_input_buffer();
                    printf("입력 오류\n");
                    break;
                }
                clear_input_buffer();

                if (user_type != USER_TYPE_TEACHER && user_type != USER_TYPE_STUDENT) {
                    printf("잘못된 사용자 구분입니다.\n");
                    break;
                }

                printf("사용자 이름: ");
                if (fgets(user_name, sizeof(user_name), stdin) == NULL) {
                    printf("입력 오류\n");
                    break;
                }
                user_name[strcspn(user_name, "\n")] = 0; // 개행 제거

                allocate_ip(db, device_key, user_type, user_name);
                break;

            case 2: // 사용 조회
                show_statistics(db);
                break;

            case 3: // 전체 할당 목록
                show_all_assignments(db);
                break;

            case 4: // IP 해제
                printf("\n=== IP 해제 ===\n");
                printf("디바이스 키: ");
                if (fgets(device_key, sizeof(device_key), stdin) == NULL) {
                    printf("입력 오류\n");
                    break;
                }
                device_key[strcspn(device_key, "\n")] = 0;

                release_ip(db, device_key);
                break;

            case 5: // 종료
                printf("\n프로그램을 종료합니다.\n");
                db_disconnect(db);
                return 0;

            default:
                printf("\n잘못된 선택입니다.\n");
                break;
        }
    }

    db_disconnect(db);
    return 0;
}
