# IP 주소 관리 시스템

C언어와 MySQL을 사용한 IP 주소 할당 및 관리 프로그램입니다.

## 기능

### 1. IP 할당
- 디바이스 키, 사용자 구분, 사용자 이름을 입력받아 자동으로 IP 할당
- 선생님: 10.10.0.0/16 대역 (10.10.0.1 ~ 10.10.255.254)
- 학생: 100.100.0.0/16 대역 (100.100.0.1 ~ 100.100.255.254)
- 중복 방지 및 자동 증분

### 2. 사용 조회 (통계)
- 선생님/학생 대역별 IP 사용 현황
- 전체/사용중/사용가능 IP 개수
- 사용률(%) 표시

### 3. 전체 할당 목록
- 할당된 모든 IP 정보 출력
- 디바이스 키, 사용자 구분, 사용자명, IP 주소, 할당일시 표시

### 4. IP 해제
- 디바이스 키로 할당된 IP 해제

## 데이터베이스 스키마

```sql
CREATE TABLE ip_assignments (
    id INT AUTO_INCREMENT PRIMARY KEY,
    device_key VARCHAR(64) UNIQUE NOT NULL,
    user_type INT NOT NULL,              -- 1: 선생님, 2: 학생
    user_name VARCHAR(64) NOT NULL,
    ip_address VARCHAR(16) UNIQUE NOT NULL,
    assigned_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
```

## 빌드 요구사항

### Windows (MSYS2)

1. MySQL Connector/C 설치:
```bash
pacman -S mingw-w64-x86_64-libmariadbclient
```

2. 컴파일:
```bash
gcc -o ip_manager.exe main.c ip_manager.c -I/mingw64/include/mysql -L/mingw64/lib -lmariadb
```

### Linux

1. MySQL 개발 라이브러리 설치:
```bash
sudo apt-get install libmysqlclient-dev
```

2. 컴파일:
```bash
gcc -o ip_manager main.c ip_manager.c $(mysql_config --cflags --libs)
```

## 실행 전 준비

### MySQL 서버 설정

1. MySQL 설치 및 실행
2. 루트 계정 설정 (기본값: root/빈 비밀번호)
3. 필요시 `ip_manager.h`에서 DB 접속 정보 수정:
```c
#define DB_HOST     "localhost"
#define DB_USER     "root"
#define DB_PASS     ""
#define DB_NAME     "ip_management"
#define DB_PORT     3306
```

### 실행

```bash
./ip_manager.exe
```

## 사용 예시

### IP 할당
```
선택: 1
=== IP 할당 ===
디바이스 키: DEVICE001
사용자 구분 (1: 선생님, 2: 학생): 1
사용자 이름: 홍길동

=== IP 할당 성공 ===
디바이스 키: DEVICE001
사용자 구분: 선생님
사용자 이름: 홍길동
할당된 IP: 10.10.0.1
===================
```

### 사용 조회
```
선택: 2

========== IP 사용 통계 ==========

[ 선생님 대역: 10.10.0.0/16 ]
  전체 IP: 65534
  사용 중: 5
  사용 가능: 65529
  사용률: 0.01%

[ 학생 대역: 100.100.0.0/16 ]
  전체 IP: 65534
  사용 중: 120
  사용 가능: 65414
  사용률: 0.18%

[ 전체 ]
  전체 IP: 131068
  사용 중: 125
  사용 가능: 130943
  사용률: 0.10%

==================================
```

## 파일 구조

- `ip_manager.h` - 헤더 파일 (구조체, 상수, 함수 선언)
- `ip_manager.c` - 핵심 기능 구현
- `main.c` - 메인 프로그램 (사용자 인터페이스)

## 주의사항

- MySQL 서버가 실행 중이어야 합니다
- 데이터베이스와 테이블은 자동으로 생성됩니다
- 같은 디바이스 키로 중복 할당 시도 시 기존 IP 반환
- /16 대역당 최대 65,534개의 IP 할당 가능

## 라이선스

교육 및 학습 목적으로 자유롭게 사용 가능합니다.
