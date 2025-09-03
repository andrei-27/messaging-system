#ifndef __COMMON_hpp__
#define __COMMON_hpp__

#include <netinet/in.h>
#include <string>
#include <sys/cdefs.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <vector>

#define TOPIC_SIZE 50
#define UDP_PAYLOAD_SIZE 1500
#define TCP_PAYLOAD_SIZE 1024
#define MAX_CONNECTIONS 128
#define MAX_SUBSCRIBER_CONNECTIONS 32
#define MAX_SUBSCRIBTIONS 1000
#define ID_SIZE 11

#define ever (;;)

enum types {INT, SHORT_REAL, FLOAT, STRING};
enum request_type {SUBSCRIBE, UNSUBSCRIBE, CONNECT, EXIT};

struct __attribute__((packed)) udp_packet {
	char topic[TOPIC_SIZE];
	u_int8_t data_type;
	char payload[UDP_PAYLOAD_SIZE];
};

struct __attribute__((packed)) tcp_request {
	char id[ID_SIZE];
	request_type type;
	char topic[TOPIC_SIZE];
};

struct __attribute__((packed)) message {
	udp_packet packet;
	sockaddr_in client_addr;
	socklen_t clen;
};

struct client {
	char id[ID_SIZE];
	int fd;
	bool connected;
	std::vector<std::string> topics;
};

int send_all(int sockfd, void *buff, size_t len);
int recv_all(int sockfd, void *buff, size_t len);


#endif // __COMMON_hpp__
