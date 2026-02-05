# My Project

C언어로 구현한 네트워크 프로그램 모음

## 프로젝트 구성

### 1. DHCP 프로토콜 구현 (DHCP/)
- **dhcp_server.exe** - DHCP 서버 프로그램
- **dhcp_client.exe** - DHCP 클라이언트 프로그램
- IP 주소 자동 할당 및 네트워크 설정

### 2. IP 주소 관리 시스템 (IP_MANAGER/)
- **ip_manager.exe** - IP 주소 할당 및 관리 프로그램
- **generate_test_data.exe** - 테스트 데이터 생성 도구
- 선생님/학생 구분 IP 대역 관리
- SQLite 데이터베이스 기반
- UTF-8 한글 지원

## 기능

### DHCP 서버/클라이언트
- DHCP Discovery/Offer/Request/Ack 4-way handshake
- IP 주소 자동 할당
- 네트워크 설정 배포 (서브넷, 게이트웨이, DNS)
- Windows Winsock API 사용

### IP 관리 시스템
- 사용자 구분별 IP 대역 관리
  - 선생님: 10.10.0.0/16 (65,534개)
  - 학생: 100.100.0.0/16 (65,534개)
- IP 할당/해제
- 사용 통계 조회
- 전체 할당 목록 조회
- SQLite 데이터베이스 저장

## 빌드 방법

### 요구사항
- GCC 컴파일러
- MinGW (Windows)
- SQLite3 라이브러리

### 빌드
```bash
make
```

개별 빌드:
```bash
make dhcp_server.exe
make dhcp_client.exe
make ip_manager.exe
```

정리:
```bash
make clean
```

## 실행 방법

### DHCP 서버/클라이언트
```bash
# 서버 실행 (관리자 권한 필요)
./dhcp_server.exe

# 클라이언트 실행 (다른 터미널)
./dhcp_client.exe
```

### IP 관리 시스템
```bash
# IP 관리 프로그램
./ip_manager.exe

# 테스트 데이터 생성 (선생님 100명)
./generate_test_data.exe
```

## 프로젝트 구조

```
my-project/
├── Makefile                    # 통합 빌드 파일
├── README.md                   # 프로젝트 설명
├── .gitignore                  # Git 제외 파일
│
├── DHCP/                       # DHCP 프로그램
│   ├── dhcp.h
│   ├── dhcp_common.c
│   ├── dhcp_server.c
│   ├── dhcp_client.c
│   └── README.md
│
└── IP_MANAGER/                 # IP 관리 시스템
    ├── ip_manager.h
    ├── ip_manager.c
    ├── main.c
    ├── generate_test_data.c
    └── README_IP_MANAGER.md
```

## 기술 스택

- **언어**: C (C11)
- **네트워크**: Winsock2 API
- **데이터베이스**: SQLite3
- **빌드**: GCC, Make
- **플랫폼**: Windows (MSYS2/MinGW)

## 주요 기능

### DHCP
- RFC 2131 기반 DHCP 프로토콜 구현
- UDP 브로드캐스트 통신
- MAC 주소 기반 IP 임대 관리

### IP 관리
- 대규모 IP 주소 풀 관리 (131,068개)
- 사용자 구분별 네트워크 세그먼트
- 실시간 통계 및 사용률 모니터링
- 중복 방지 및 자동 증분

## 라이선스

교육 및 학습 목적으로 자유롭게 사용 가능합니다.

## 작성자

Claude Code & Student

## 날짜

2026-02-05
