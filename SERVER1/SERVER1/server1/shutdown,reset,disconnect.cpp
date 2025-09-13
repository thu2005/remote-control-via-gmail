#include "all.h"

void processShutdown() {
   
    system("shutdown /s /f /t 0");
}
void processReset() {
    // Lệnh shutdown để khởi động lại máy tính trên Windows
    system("shutdown /r /f /t 0");
}

void processDisconnect(int clientSocket) {
    // Gửi thông báo xác nhận ngắt kết nối đến client
    std::string confirmationMessage = "Server: Connection terminated.";
    send(clientSocket, confirmationMessage.c_str(), confirmationMessage.size(), 0);

    // Đóng socket kết nối với client
    closesocket(clientSocket);

    // Thông báo server-side
    std::cout << "Client disconnected." << std::endl;
}