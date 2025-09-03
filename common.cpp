#include "common.hpp"
#include <sys/socket.h>

int recv_all(int sockfd, void *buffer, size_t len) {
	size_t bytes_received = 0;
	size_t bytes_remaining = len;

	while (bytes_remaining) {
		int rc = recv(sockfd, buffer, len, 0);
		if (rc < 0) {
			return rc;
		}

		bytes_received += rc;
		bytes_remaining -= rc;
	}

	return bytes_received;
}

int send_all(int sockfd, void *buffer, size_t len) {
	size_t bytes_sent = 0;
	size_t bytes_remaining = len;

	while (bytes_remaining) {
		int rc = send(sockfd, buffer, len, 0);
		if (rc < 0) {
			return rc;
		}

		bytes_sent += rc;
		bytes_remaining -= rc;
	}

	return bytes_sent;
}
