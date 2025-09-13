#include "all.h"

int main()
{
    std::string client_id = "8246397283-mu8evrl07dic39nkv3nr4tqrsadvh9kr.apps.googleusercontent.com"; // Thay thế bằng Client ID của bạn
    std::string client_secret = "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";                                // Thay thế bằng Client Secret của bạn
    std::string refresh_token = "YOUR_REFRESH_TOKEN";                                                 // Thay thế bằng Refresh Token của bạn
    std::string accessToken = getAccessTokenFromRefreshToken(client_id, client_secret, refresh_token);

    // Access token của bạn
    // if (isAccessTokenValid(accessToken))
    // std::cout << 1 << std::endl;

    // Đặt mã hóa UTF-8 cho đầu vào và đầu ra
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    if (!InitializeWinsock())
    {
        return 1;
    }

    SOCKET clientSocket = CreateClientSocket();
    if (clientSocket == INVALID_SOCKET)
    {
        WSACleanup();
        return 1;
    }

    std::string serverIp = "127.0.0.1";
    // std::string serverIp = "192.168.43.127";
    int serverPort = 8080;
    if (!ConnectToServer(clientSocket, serverIp, serverPort))
    {
        Cleanup(clientSocket);
        return 1;
    }

    // Chạy hàm kiểm tra email liên tục
    checkMailLoop2(accessToken, clientSocket);

    Cleanup(clientSocket);

    return 0;
}