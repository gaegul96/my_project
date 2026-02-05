CC = gcc
CFLAGS = -Wall -Wextra -g -finput-charset=UTF-8 -fexec-charset=UTF-8
LDFLAGS_DHCP = -lws2_32
LDFLAGS_IPMGR = -lsqlite3

# DHCP 디렉토리 설정
DHCP_DIR = DHCP
DHCP_SOURCES = $(DHCP_DIR)/dhcp_server.c $(DHCP_DIR)/dhcp_client.c $(DHCP_DIR)/dhcp_common.c
DHCP_HEADERS = $(DHCP_DIR)/dhcp.h

# IP_MANAGER 디렉토리 설정
IPMGR_DIR = IP_MANAGER
IPMGR_SOURCES = $(IPMGR_DIR)/main.c $(IPMGR_DIR)/ip_manager.c
IPMGR_HEADERS = $(IPMGR_DIR)/ip_manager.h

all: dhcp_server.exe dhcp_client.exe ip_manager.exe

# DHCP 프로그램
dhcp_server.exe: $(DHCP_DIR)/dhcp_server.c $(DHCP_DIR)/dhcp_common.c $(DHCP_HEADERS)
	$(CC) $(CFLAGS) -I./$(DHCP_DIR) -o dhcp_server.exe $(DHCP_DIR)/dhcp_server.c $(DHCP_DIR)/dhcp_common.c $(LDFLAGS_DHCP)

dhcp_client.exe: $(DHCP_DIR)/dhcp_client.c $(DHCP_DIR)/dhcp_common.c $(DHCP_HEADERS)
	$(CC) $(CFLAGS) -I./$(DHCP_DIR) -o dhcp_client.exe $(DHCP_DIR)/dhcp_client.c $(DHCP_DIR)/dhcp_common.c $(LDFLAGS_DHCP)

# IP 관리 프로그램
ip_manager.exe: $(IPMGR_SOURCES) $(IPMGR_HEADERS)
	$(CC) $(CFLAGS) -I./$(IPMGR_DIR) -o ip_manager.exe $(IPMGR_SOURCES) $(LDFLAGS_IPMGR)

clean:
	rm -f dhcp_server.exe dhcp_client.exe ip_manager.exe *.o *.db

.PHONY: all clean
