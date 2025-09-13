#include "all.h"

// Khởi tạo Winsock
bool InitializeWinsock() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Winsock initialization failed. Error Code: " << WSAGetLastError() << std::endl;
        return false;
    }
    return true;
}

// Tạo socket client
SOCKET CreateClientSocket() {
    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed. Error Code: " << WSAGetLastError() << std::endl;
    }
    return clientSocket;
}

// Kết nối đến server
bool ConnectToServer(SOCKET clientSocket, const std::string& ipAddress, int port) {
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    // Sử dụng inet_pton để chuyển đổi địa chỉ IP
    if (inet_pton(AF_INET, ipAddress.c_str(), &serverAddr.sin_addr) <= 0) {
        std::cerr << "Invalid address/ Address not supported." << std::endl;
        return false;
    }

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Connection to server failed. Error Code: " << WSAGetLastError() << std::endl;
        return false;
    }
    std::cout << "Connected to server at " << ipAddress << ":" << port << std::endl;
    return true;
}

// Gửi tin nhắn đến server
bool SendMessageToServer(SOCKET clientSocket, const std::string& message) {
    if (send(clientSocket, message.c_str(), message.length(), 0) == SOCKET_ERROR) {
        std::cerr << "Send failed. Error Code: " << WSAGetLastError() << std::endl;
        return false;
    }
    std::cout << "Message sent to server: " << message << std::endl;
    return true;
}

// Nhận kết quả từ server
std::string ReceiveMessageFromServer(SOCKET& clientSocket) {
    char buffer[1024] = { 0 };
    int bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesRead > 0) {
        buffer[bytesRead] = '\0';
        return std::string(buffer);
    }
    return "";
}

// Đóng kết nối và giải phóng Winsock
void Cleanup(SOCKET clientSocket) {
    closesocket(clientSocket);
    WSACleanup();
}


