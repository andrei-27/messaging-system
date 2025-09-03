# CXXFLAGS= -Wall -Wextra -std=c++17 -g
# CXX=g++

# build: server subscriber

# server: server.o
# 	$(CXX) $^ -o $@ $(CXXFLAGS)

# subscriber: subscriber.o
# 	$(CXX) $^ -o $@ $(CXXFLAGS)

# clean:
# 	rm *.o server

CC=g++
CFLAGS=-Wall -Werror -Wno-error=unused-variable -g

build: server subscriber

server: server.cpp common.cpp
	$(CC) -o $@ $^ $(CFLAGS)

subscriber: subscriber.cpp common.cpp
	$(CC) -o $@ $^ $(CFLAGS)

clean:
	rm -rf server subscriber *.o
