// deburn3 web build: ws2tcpip.h on POSIX (getaddrinfo & co. come from netdb.h).
#pragma once
#include <winsock2.h>
#include <netdb.h>
typedef int socklen_t_;
