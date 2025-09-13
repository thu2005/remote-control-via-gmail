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

// Tạo socket server
SOCKET CreateServerSocket() {
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed. Error Code: " << WSAGetLastError() << std::endl;
        return INVALID_SOCKET;
    }
    return serverSocket;
}

// Gán địa chỉ và cổng cho socket server
bool BindServerSocket(SOCKET serverSocket, int port) {
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed. Error Code: " << WSAGetLastError() << std::endl;
        return false;
    }
    return true;
}

// Lắng nghe kết nối từ client
bool ListenOnSocket(SOCKET serverSocket) {
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Listen failed. Error Code: " << WSAGetLastError() << std::endl;
        return false;
    }
    std::cout << "Server is listening on port 8080..." << std::endl;
    return true;
}

// Chấp nhận kết nối từ client
SOCKET AcceptClientConnection(SOCKET serverSocket) {
    sockaddr_in clientAddr;
    int clientAddrSize = sizeof(clientAddr);
    SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientAddrSize);
    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "Accept failed. Error Code: " << WSAGetLastError() << std::endl;
    }
    else {
        std::cout << "Client connected!" << std::endl;
    }
    return clientSocket;
}




void processSendmail(int clientSocket) {
    std::string response = "Mail sent successfully.";
    send(clientSocket, response.c_str(), response.size(), 0);
}


// Nhận dữ liệu từ client
void ReceiveMessage(SOCKET clientSocket, bool& flag) {
    char buffer[1024] = { 0 };
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0'; // Đảm bảo buffer kết thúc đúng
        std::string receivedMessage(buffer); // Chuyển buffer sang std::string một lần duy nhất

        std::cout << "Received message from client: " << receivedMessage << std::endl;
        // TEST 
        if (receivedMessage == "send mail") {
            processSendmail(clientSocket);
        }

        // SCREENSHOT
        else if (receivedMessage == "screenshot") {
            processScreenshot(clientSocket);
        }

        // KEYLOGGER
        else if (std::regex_match(receivedMessage, std::regex(R"(keylogger-\d+s)"))) {
            std::smatch match;
            if (std::regex_match(receivedMessage, match, std::regex(R"(keylogger-(\d+)s)"))) {
                std::string timeValue = match[1]; // Lấy giá trị thời gian từ lệnh
                std::cout << "Time value extracted: " << timeValue << " seconds" << std::endl;
                int timeToDo = std::stoi(timeValue);
                keyPressHandler(clientSocket, timeToDo);
            }
        }

        // LOCK KEYBOARD
        else if (std::regex_match(receivedMessage, std::regex(R"(lock keyboard-\d+s)"))) {
            std::smatch match;
            if (std::regex_match(receivedMessage, match, std::regex(R"(lock keyboard-(\d+)s)"))) {
                std::string timeValue = match[1]; // Lấy giá trị thời gian từ lệnh
                std::cout << "Time value extracted: " << timeValue << " seconds" << std::endl;
                int timeToDo = std::stoi(timeValue);
                processkeyboardLock(clientSocket, timeToDo);

            }
        }


        // WEBCAM
        else if (std::regex_match(receivedMessage, std::regex(R"(webcam-\d+s)"))) {
            std::smatch match;
            if (std::regex_match(receivedMessage, match, std::regex(R"(webcam-(\d+)s)"))) {
                std::string timeValue = match[1]; // Lấy giá trị thời gian từ lệnh
                std::cout << "Time value extracted: " << timeValue << " seconds" << std::endl;
                int timeToDo = std::stoi(timeValue);
                webcam(clientSocket, timeToDo);
            }
        }

        // DELETE FILE
        else if (std::regex_match(receivedMessage, std::regex(R"(delete file\s+\"(.+)\"$)"))) {
            std::smatch match;
            std::regex deleteFileRegex(R"(delete file\s+\"(.+)\"$)");

            if (std::regex_search(receivedMessage, match, deleteFileRegex)) {
                std::string filePath = match[1].str(); // Đường dẫn file nằm giữa dấu ngoặc kép

                // Chuyển thành "\\"
                std::string escapedPath = escapeBackslashes(filePath);

                // Chuyển sang std::wstring
                std::wstring path = convertToWString(escapedPath);


                std::cout << "File path: " << filePath << std::endl;

                if (!fileExists(path)) {
                    std::string response = "File does not exist!";
                    send(clientSocket, response.c_str(), response.size(), 0);
                }
                else {
                    deleteFile(clientSocket, path);
                }
            }
        }

        // SEND FILE
        else if (std::regex_match(receivedMessage, std::regex(R"(send file\s+\"(.+)\"$)"))) {
            std::smatch match;
            std::regex sendFileRegex(R"(send file\s+\"(.+)\"$)");

            if (std::regex_search(receivedMessage, match, sendFileRegex)) {
                std::string filePath = match[1].str(); // Đường dẫn file nằm giữa dấu ngoặc kép

                // Chuyển thành "\\"
                std::string escapedPath = escapeBackslashes(filePath);

                // Chuyển sang std::wstring
                std::wstring path = convertToWString(escapedPath);


                std::cout << "File path: " << filePath << std::endl;

                if (!fileExists(path)) {
                    std::string response = "File does not exist!";
                    std::cout << response << std::endl;
                    send(clientSocket, response.c_str(), response.size(), 0);
                }
                else {
                    std::string response = "File exist!";
                    std::cout << response << std::endl;
                    send(clientSocket, response.c_str(), response.size(), 0);
                    sendFile2(path, clientSocket);
                }
            }
        }

        // COPY FILE
        else if (std::regex_match(receivedMessage, std::regex(R"(copy file\s+\"(.+)\"$)"))) {
            std::smatch match;
            std::regex copyFileRegex(R"(copy file\s+\"(.+)\"$)");

            if (std::regex_search(receivedMessage, match, copyFileRegex)) {
                std::string filePath = match[1].str(); // Đường dẫn file nằm giữa dấu ngoặc kép

                // Chuyển thành "\\"
                std::string escapedPath = escapeBackslashes(filePath);

                // Chuyển sang std::wstring
                std::wstring path = convertToWString(escapedPath);


                std::cout << "File path: " << filePath << std::endl;

                if (!fileExists(path)) {
                    std::string response = "File does not exist!";
                    std::cout << response << std::endl;
                    send(clientSocket, response.c_str(), response.size(), 0);
                }
                else {
                    std::string response = "File exist!";
                    std::cout << response << std::endl;
                    send(clientSocket, response.c_str(), response.size(), 0);
                    copyFile(path, clientSocket);

                }
            }
        }

        // SHUT DOWN
        else if (receivedMessage == "shutdown") {

            string reponseShutdown = "Shutdown Command Received";
            send(clientSocket, reponseShutdown.c_str(), reponseShutdown.size(), 0);
            std::this_thread::sleep_for(std::chrono::seconds(5));
            processShutdown();
        }

        // RESET
        else if (receivedMessage == "reset") {
            string responseReset = "Reset Command Received";
            send(clientSocket, responseReset.c_str(), responseReset.size(), 0);

            // Đợi một khoảng thời gian nhỏ trước khi thực hiện reset
            std::this_thread::sleep_for(std::chrono::seconds(5));

            processReset();
        }

        // LIST RUNNING PROCESS
        else if (receivedMessage == "list running process") {
            processProcess(clientSocket);
        }

        // LIST RUNNING APP
        else if (receivedMessage == "list running app") {
            processRunningApp(clientSocket);
        }

        // LIST APP
        else if (receivedMessage == "list installed app") {
            processInstalledApp(clientSocket);
        }

        // TERMINATE APP/PROCESS
        else if (std::regex_match(receivedMessage, std::regex(R"(terminate app/process-\d+)"))) {
            //dau tien la server phai nhan pid tu client
          //tat pid tu thong diep nhan
            std::smatch match;

            // Kiểm tra nếu khớp và trích xuất PID
            if (std::regex_match(receivedMessage, match, std::regex(R"(terminate app/process-(\d+))"))) {
                DWORD pid = std::stoul(match[1].str());  // Chuyển đổi PID từ chuỗi sang DWORD

                // Gọi hàm tắt tiến trình với PID nhận được
                processTurnOff(pid, clientSocket);
            }
            else {
                std::cerr << "Failed to extract PID from the message." << std::endl;
            }
        }

        // OPEN APP BY PATH
        else if (std::regex_match(receivedMessage, std::regex(R"(open app by path-.*)"))) {

            std::smatch match;
            if (std::regex_match(receivedMessage, match, std::regex(R"(open app by path-(.*))"))) {
                std::string appPath = match[1].str();  // Trích xuất đường dẫn từ thông điệp
                processopenbyPath(clientSocket, appPath);
            }
            else {
                std::cerr << "Failed to extract app path from the message." << std::endl;
                string reponse = "Failed to extract app path from the message.";
                send(clientSocket, reponse.c_str(), reponse.size(), 0);
            }
        }

        // OPEN APP BY NAME
        else if (receivedMessage.substr(0, 17) == "open app by name-") {
            string appName = receivedMessage.substr(17);
            processopenappName(clientSocket, appName);
        }

        // DISCONNECT
        else if (receivedMessage == "disconnect") {
            processDisconnect(clientSocket);
            flag = false;
        }

        else {
            std::cerr << "Receive failed. Error Code: " << WSAGetLastError() << std::endl;
        }
    }
}

// Đóng kết nối và giải phóng Winsock
void Cleanup(SOCKET serverSocket, SOCKET clientSocket) {
    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();
}


#if 1

int main() {
    // Đặt mã hóa UTF-8 cho đầu vào và đầu ra
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    // Khoi tao winsock
    if (!InitializeWinsock()) {
        return 1;
    }

    // Tao SOCKET SERVER
    SOCKET serverSocket = CreateServerSocket();
    if (serverSocket == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    // Gan dia chi va cong cho SERVER
    if (!BindServerSocket(serverSocket, 8080)) {
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Lang nghe ket noi tu CLIENT
    if (!ListenOnSocket(serverSocket)) {
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Chap nhan ket noi tu CLIENT
    SOCKET clientSocket = AcceptClientConnection(serverSocket);
    bool flag = true;
    while (clientSocket != INVALID_SOCKET) {
        ReceiveMessage(clientSocket, flag);
        if (flag == false)
            break;
    }

    // Dong ket noi va giai phong tai nguyen
    Cleanup(serverSocket, clientSocket);
    return 0;
}

#endif