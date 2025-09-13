#pragma once

#ifndef CLIENT_H
#define CLIENT_H
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h> // Thư viện cho inet_pton
#pragma comment(lib, "ws2_32.lib")

#define _WINSOCK_DEPRECATED_NO_WARNINGS

bool InitializeWinsock();
SOCKET CreateClientSocket();
bool ConnectToServer(SOCKET clientSocket, const std::string& ipAddress, int port);
bool SendMessageToServer(SOCKET clientSocket, const std::string& message);
void Cleanup(SOCKET clientSocket);

#endif