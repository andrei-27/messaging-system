#include <asm-generic/socket.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <string.h>
#include <string>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <poll.h>
#include <netinet/tcp.h>
#include <map>
#include <utility>
#include <vector>

#include "util.hpp"
#include "common.hpp"

message recv_a_message(int sockfd) {
	udp_packet packet;
	sockaddr_in client_addr;
	socklen_t clen = sizeof(client_addr);

	memset(&packet, 0, sizeof(udp_packet));

	int rc = recvfrom(sockfd, &packet, sizeof(udp_packet), 0, (sockaddr *)&client_addr, &clen);

	int ack = 0;
	rc = sendto(sockfd, &ack, sizeof(ack), 0, (sockaddr *)&client_addr, clen);
	DIE(rc < 0, "send");

	message message;
	memset(&message, 0, sizeof(struct message));
	message.clen = clen;
	message.client_addr = client_addr;
	message.packet = packet;

	return message;
}

bool check_topic_match(std::vector<std::string> topics, std::vector<std::string> message_tokens) {
	char *token;

	for (const auto &topic : topics) {
		token = strtok((char*)topic.c_str(), "/");
		std::vector<std::string> topic_tokens;
		while (token != NULL) {
			topic_tokens.push_back(token);
			token = strtok(NULL, "/");
		}

		size_t topic_index = 0;
		size_t message_index = 0;

		while (topic_index < topic_tokens.size() && message_index < message_tokens.size()) {
			if (topic_tokens[topic_index] == "+" || topic_tokens[topic_index] == message_tokens[message_index]) {
				topic_index++;
				message_index++;
			} else if (topic_tokens[topic_index].compare("*") == 0) {
				while (message_index < message_tokens.size() && message_tokens[message_index] != topic_tokens[topic_index + 1]) {
					message_index++;
				}
				topic_index++;
			} else {
				break;
			}
		}
		if (topic_index == topic_tokens.size() && message_index == message_tokens.size()) {
			return true;
		}
	}

	return false;
}

void run_server(int udp_sockfd, int tcp_sockfd) {
	std::vector<client> clients;
	std::map<uint16_t, std::pair<in_addr, uint16_t>> ports;
	std::vector<pollfd> poll_fds;
	int num_sockets = 3; // udp listen + tcp listen + keyboard
	int rc;

	rc = listen(tcp_sockfd, MAX_CONNECTIONS);
	DIE(rc < 0, "listen");

	// STDIN
	poll_fds.push_back(pollfd{STDIN_FILENO, POLLIN, 0});

	// UDP
	poll_fds.push_back(pollfd{udp_sockfd, POLLIN, 0});

	// TCP
	poll_fds.push_back(pollfd{tcp_sockfd, POLLIN, 0});

	for ever {
		rc = poll(&poll_fds[0], num_sockets, -1);
		DIE(rc < 0, "poll");

		// STDIN
		if (poll_fds[0].revents & POLLIN && poll_fds[0].fd == STDIN_FILENO) {
			char s[TCP_PAYLOAD_SIZE];

			std::cin.getline(s, TCP_PAYLOAD_SIZE);

			if (strncmp(s, "exit", 4) == 0) {
				for (int i = 1 ; i < num_sockets ; ++i) {
					if (i >= 3) {
						message request;
						memset(&request, 0, sizeof(tcp_request));
						strcpy(request.packet.topic, "exit");
						send_all(poll_fds[i].fd, &request, sizeof(message));
					}
					close(poll_fds[i].fd);
				}
				return;
			} else {
				std::cout << "Unknown command\n";
			}
		}

		// UDP
		if (poll_fds[1].revents & POLLIN && poll_fds[1].fd == udp_sockfd) {
			message message = recv_a_message(udp_sockfd);

			char s[TOPIC_SIZE + 1];
			strcpy(s, message.packet.topic);

			//split the message topic at / characters using strtok
			char *token = strtok(s, "/");
			std::vector<std::string> message_tokens;
			while (token != NULL) {
				message_tokens.push_back(token);
				token = strtok(NULL, "/");
			}
			
			for (size_t i = 0 ; i < clients.size() ; ++i) {
				if (clients[i].connected == false) {
					continue;
				}
				std::vector<std::string> topics = clients[i].topics;
				if (check_topic_match(topics, message_tokens)) {
					int rc = send(clients[i].fd, &message, sizeof(message), 0);
					DIE(rc < 0, "send udp failed");
				}
			}
		}

		// TCP
		if (poll_fds[2].revents & POLLIN && poll_fds[2].fd == tcp_sockfd) {
			// Am primit o cerere de conexiune pe socketul de listen, pe
			// care o acceptam

			struct sockaddr_in cli_addr;
			socklen_t cli_len = sizeof(cli_addr);
			const int newsockfd = accept(tcp_sockfd, (struct sockaddr *)&cli_addr, &cli_len);
			DIE(newsockfd < 0, "accept");

			int enable = 1;
			setsockopt(newsockfd, SOL_SOCKET, SO_REUSEADDR | TCP_NODELAY, &enable, sizeof(int));
			DIE(newsockfd < 0, "setsockopt failed");

			// Adaugam noul socket intors de accept() la multimea
			// descriptorilor de citire
			poll_fds.push_back(pollfd{newsockfd, POLLIN, 0});
			num_sockets++;

			ports[newsockfd] = std::make_pair(cli_addr.sin_addr, cli_addr.sin_port);
		}

		for (int i = 3 ; i < num_sockets ; ++i) {
			if (poll_fds[i].revents & POLLIN) {
				tcp_request request;
				memset(&request, 0, sizeof(tcp_request));
				recv_all(poll_fds[i].fd, &request, sizeof(tcp_request));

				bool found = false;
				for (size_t j = 0 ; j < clients.size() ; ++j) {
					if (strcmp(clients[j].id, request.id) == 0 && clients[j].connected == true && request.type == CONNECT) {
						printf("Client %s already connected.\n", request.id);
						num_sockets--;
						ports.erase(poll_fds[i].fd);
						
						message request;
						memset(&request, 0, sizeof(tcp_request));
						strcpy(request.packet.topic, "exit");
						send_all(poll_fds[i].fd, &request, sizeof(message));
						close(poll_fds[i].fd);
						poll_fds.erase(poll_fds.begin() + i);
						found = true;
						break;
					} else if (strcmp(clients[j].id, request.id) == 0 && clients[j].connected == false && request.type == CONNECT) {
						clients[j].connected = true;

						for (int k = 3 ; k < num_sockets ; ++k) {
							if (poll_fds[k].fd == 0) {
								poll_fds[k].fd = poll_fds[i].fd;
								num_sockets--;
								poll_fds.erase(poll_fds.begin() + i);
								break;
							}
						}

						std::cout << "New client " << request.id << " connected from " << inet_ntoa(ports[poll_fds[i].fd].first) << ":" << ntohs(ports[poll_fds[i].fd].second) << "\n";
						ports[poll_fds[i].fd] = std::make_pair(ports[poll_fds[i].fd].first, ports[poll_fds[i].fd].second);
						found = true;
						break;
					}
				}

				if (found) {
					break;
				}

				switch (request.type) {
					case CONNECT: {
						std::cout << "New client " << request.id << " connected from " << inet_ntoa(ports[poll_fds[i].fd].first) << ":" << ntohs(ports[poll_fds[i].fd].second) << "\n";
						client new_client;
						strcpy(new_client.id, request.id);
						new_client.fd = poll_fds[i].fd;
						new_client.connected = true;
						clients.push_back(new_client);
						break;
					}
					case SUBSCRIBE: {
						char topic[TOPIC_SIZE + 1];
						memset(topic, 0, sizeof(topic));
						strncpy(topic, request.topic, TOPIC_SIZE);
						clients[i - 3].topics.push_back(topic);
						break;
					}
					case UNSUBSCRIBE: {
						for (size_t j = 0 ; j < clients[i - 3].topics.size() ; ++j) {
							if (clients[i - 3].topics[j] == request.topic) {
								clients[i - 3].topics.erase(clients[i - 3].topics.begin() + j);
								break;
							}
						}
						break;
					}
					case EXIT: {
						printf("Client %s disconnected.\n", request.id);
						clients[i - 3].connected = false;
						close(poll_fds[i].fd);
						poll_fds[i].fd = 0;
						break;
					}
				}
			}
		}
	}
}

int main(int argc, char **argv) {
	setvbuf(stdout, NULL, _IONBF, BUFSIZ);

	int udp_sockfd;
	int tcp_sockfd;
	sockaddr_in servaddr;

	DIE((argc != 2), "Usage: ./server <PORT_DORIT>");

	// Fill the details on what destination port should the
	// datagrams have to be sent to our process.
	memset(&servaddr, 0, sizeof(servaddr));
	servaddr.sin_family = AF_INET; // IPv4
	servaddr.sin_addr.s_addr = INADDR_ANY;
	servaddr.sin_port = htons(atoi(argv[1]));

	// Creating udp socket file descriptor
	if ((udp_sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
		perror("udp socket creation failed");
		exit(EXIT_FAILURE);
	}

	// Creating tcp socket file descriptor
	if ((tcp_sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
		perror("tcp socket creation failed");
		exit(EXIT_FAILURE);
	}

	// Make ports reusable, in case we run this really fast two times in a row
	const int enable = 1;
	if (setsockopt(udp_sockfd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
		perror("setsockopt(SO_REUSEADDR) failed");

	if (setsockopt(tcp_sockfd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
		perror("setsockopt(SO_REUSEADDR) failed");

	// Bind the socket with the server address. 
	int rc;
	rc = bind(udp_sockfd, (const sockaddr *)&servaddr, sizeof(servaddr));
	DIE(rc < 0, "bind udp failed");

	rc = bind(tcp_sockfd, (const sockaddr *)&servaddr, sizeof(servaddr));
	DIE(rc < 0, "bind tcp failed");

	run_server(udp_sockfd, tcp_sockfd);

	close(udp_sockfd);
	close(tcp_sockfd);

	return 0;
}
