#include <asm-generic/socket.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <ostream>
#include <string.h>
#include <string>
#include <sys/poll.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <poll.h>
#include <netinet/tcp.h>
#include <cmath>

#include "util.hpp"
#include "common.hpp"

char* getTopic(char* str) {
	while (*str == ' ') {
		str++;
	}
	char* space = strchr(str, ' ');
	return space + 1;
}

void print_subscription(message message) {
	udp_packet packet = message.packet;
	printf("%s:%d - %s", inet_ntoa(message.client_addr.sin_addr), ntohs(message.client_addr.sin_port), packet.topic);

	switch (packet.data_type) {
		case INT: {
			int8_t sign = packet.payload[0];
			int64_t number = ntohl(*(u_int32_t *)(packet.payload + 1));

			if (sign)
				number = -number;

			printf(" - INT - %ld\n", number);
			break;
		}
		case SHORT_REAL: {
			float real = ntohs(*(u_int16_t *)packet.payload) / 100.0;
			printf(" - SHORT_REAL - %.2f\n", real);
			break;
		}
		case FLOAT: {
			int8_t sign = packet.payload[0];
			float number = ntohl(*(u_int32_t *)(packet.payload + 1));
			int8_t power = *(int8_t *)(packet.payload + 5);

			if (sign)
				number = -number;
			
			printf(" - FLOAT - %.4f\n", number / (float) pow(10, power));
			break;
		}
		case STRING: {
			printf(" - STRING - %s\n", packet.payload);
			break;
		}
	}
}

void run_subscriber(int sockfd, char *id) {
	// Connect to server
	tcp_request request;
	memset(&request, 0, sizeof(tcp_request));
	strncpy(request.id, id, ID_SIZE);
	request.type = CONNECT;
	send_all(sockfd, &request, sizeof(tcp_request));

	pollfd poll_fds[2];
	int num_sockets = 2; // server listen + keyboard
	int rc;
	char buf[TCP_PAYLOAD_SIZE + 1];
	memset(buf, 0, TCP_PAYLOAD_SIZE + 1);

	// STDIN
	poll_fds[0].fd = STDIN_FILENO;
	poll_fds[0].events = POLLIN;
	poll_fds[0].revents = 0;

	// Server
	poll_fds[1].fd = sockfd;
	poll_fds[1].events = POLLIN;
	poll_fds[1].revents = 0;

	for ever {
		rc = poll(poll_fds, num_sockets, -1);
		DIE(rc < 0, "poll");

		// STDIN
		if (poll_fds[0].revents & POLLIN && poll_fds[0].fd == STDIN_FILENO) {
			char s[TCP_PAYLOAD_SIZE];
			std::cin.getline(s, TCP_PAYLOAD_SIZE);

			memset(&request, 0, sizeof(tcp_request));
			strncpy(request.id, id, ID_SIZE);

			if (strncmp(s, "exit", 4) == 0) {
				request.type = EXIT;
				send_all(sockfd, &request, sizeof(tcp_request));
				return;
			} else if (strncmp(s, "subscribe", 9) == 0) {
				request.type = SUBSCRIBE;
				strcpy(request.topic, getTopic(s));
				printf("Subscribed to topic %s\n", request.topic);
			} else if (strncmp(s, "unsubscribe", 11) == 0) {
				request.type = UNSUBSCRIBE;
				strcpy(request.topic, getTopic(s));
				printf("Unsubscribed from topic %s\n", request.topic);
			} else {
				std::cout << "Unknown command\n";
			}
			send_all(sockfd, &request, sizeof(tcp_request));
		}

		// Server
		else if (poll_fds[1].revents & POLLIN && poll_fds[1].fd == sockfd) {
			message message;
			recv_all(sockfd, &message, sizeof(message));

			if (!strncmp(message.packet.topic, "exit", 4)) {
				return;
			}

			print_subscription(message);
		}
	}

	for (int i = 0 ; i < num_sockets ; ++i) {
		close(poll_fds[i].fd);
	}
}


int main(int argc, char **argv) {
	setvbuf(stdout, NULL, _IONBF, BUFSIZ);

	int sockfd;
	int rc;
	sockaddr_in servaddr;

	DIE((argc != 4), "Usage: ./subscriber <ID_CLIENT> <IP_SERVER> <PORT_SERVER>\n");

	// Creating udp socket file descriptor
	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) { //SOCK_STREAM
		perror("udp socket creation failed");
		exit(EXIT_FAILURE);
	}

	int enable = 1;
	setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR | TCP_NODELAY, &enable, sizeof(int));
	DIE(sockfd < 0, "setsockopt udp failed");

	memset(&servaddr, 0, sizeof(sockaddr_in));
	servaddr.sin_family = AF_INET;
	servaddr.sin_port = htons(atoi(argv[3]));
	rc = inet_pton(AF_INET, argv[2], &servaddr.sin_addr.s_addr);

	rc = connect(sockfd, (sockaddr *)&servaddr, sizeof(sockaddr_in));
	DIE(rc < 0, "bind udp failed");

	run_subscriber(sockfd, argv[1]);

	close(sockfd);
	return 0;
}
