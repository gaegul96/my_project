# DHCP 프로토콜 처리 프로그램

C언어로 구현한 DHCP (Dynamic Host Configuration Protocol) 클라이언트와 서버 프로그램입니다.

## 파일 구조

- `dhcp.h` - DHCP 패킷 구조체 및 상수 정의
- `dhcp_common.c` - 공통 유틸리티 함수
- `dhcp_server.c` - DHCP 서버 구현
- `dhcp_client.c` - DHCP 클라이언트 구현
- `Makefile` - 빌드 설정

## 기능

### DHCP 서버
- DHCP Discover 메시지 수신
- DHCP Offer 메시지 전송
- DHCP Request 메시지 수신
- DHCP Ack 메시지 전송
- IP 주소 풀 관리 (192.168.1.100 - 192.168.1.200)
- 임대 시간 관리 (기본 3600초)
- MAC 주소 기반 임대 추적

### DHCP 클라이언트
- DHCP Discover 메시지 전송
- DHCP Offer 메시지 수신
- DHCP Request 메시지 전송
- DHCP Ack 메시지 수신
- 네트워크 설정 정보 표시 (IP, 서브넷 마스크, 게이트웨이, DNS)

## 빌드 방법

```bash
make
```

또는 개별 빌드:

```bash
make dhcp_server
make dhcp_client
```

## 실행 방법

### Linux/Unix 시스템

1. 서버 실행 (root 권한 필요):
```bash
sudo ./dhcp_server
```

2. 다른 터미널에서 클라이언트 실행:
```bash
sudo ./dhcp_client
```

### 주의사항

- DHCP는 특권 포트(67, 68)를 사용하므로 root 권한이 필요합니다
- Windows에서는 Winsock API를 사용하도록 코드 수정이 필요합니다
- 실제 네트워크 인터페이스에 영향을 줄 수 있으므로 테스트 환경에서 실행하세요

## DHCP 프로토콜 흐름

1. **DHCP Discover**: 클라이언트가 브로드캐스트로 DHCP 서버 탐색
2. **DHCP Offer**: 서버가 사용 가능한 IP 주소 제안
3. **DHCP Request**: 클라이언트가 제안받은 IP 주소 요청
4. **DHCP Ack**: 서버가 IP 주소 할당 확인 및 네트워크 설정 전송

## 서버 설정

기본 설정 (dhcp_server.c에서 수정 가능):
- 서버 IP: 192.168.1.1
- 서브넷 마스크: 255.255.255.0
- 게이트웨이: 192.168.1.1
- DNS 서버: 8.8.8.8
- IP 풀: 192.168.1.100 - 192.168.1.200
- 임대 시간: 3600초 (1시간)

## 제한사항

- 단순화된 구현으로 실제 프로덕션 환경에는 적합하지 않습니다
- DHCP Decline, Release, Inform 메시지는 부분적으로만 지원됩니다
- 임대 시간 만료 후 자동 회수 기능이 없습니다
- 영구 저장소가 없어 서버 재시작 시 임대 정보가 초기화됩니다

## 라이선스

교육 및 학습 목적으로 자유롭게 사용 가능합니다.
