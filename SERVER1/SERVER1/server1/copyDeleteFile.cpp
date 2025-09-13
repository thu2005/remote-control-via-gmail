#include "all.h"

// Hàm chuyển std::string (UTF-8) sang std::wstring (UTF-16)
std::wstring convertToWString(const std::string& input) {
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, input.c_str(), (int)input.size(), NULL, 0);
    std::wstring output(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, input.c_str(), (int)input.size(), &output[0], size_needed);
    return output;
}

// Hàm thay thế dấu \ thành "\\"
std::string escapeBackslashes(const std::string& input) {
std::string output = input;
size_t pos = 0;
while ((pos = output.find("\\", pos)) != std::string::npos) {
    output.insert(pos, "\\");
    pos += 2;
}
return output;
}

// Kiểm tra sự tồn tại của file
bool fileExists(const std::wstring& filePath) {
    //std::wifstream file(filePath);
    //return file.good();  // Kiểm tra xem file có thể mở được không

    DWORD fileAttr = GetFileAttributesW(filePath.c_str());
    return (fileAttr != INVALID_FILE_ATTRIBUTES && !(fileAttr & FILE_ATTRIBUTE_DIRECTORY));
}

// Hàm xóa file
bool deleteFile(int clientSocket,const std::wstring& filePath) {
    if (DeleteFile(filePath.c_str())) {
        std::string response = "File deleted successfully!";
        send(clientSocket, response.c_str(), response.size(), 0);
        return true;
    }
    else {
        std::string response = "Failed to delete file!";
        send(clientSocket, response.c_str(), response.size(), 0);
        return false;
    }
}

// Hàm gửi (copy) file vào thư mục hiện tại (khong xoa mat file)
void sendFile(const std::wstring& filePath) {
    // Lấy tên file từ đường dẫn file
    std::wstring fileName = filePath.substr(filePath.find_last_of(L"\\") + 1);

    // Lấy đường dẫn thư mục hiện tại
    std::wstring currentDirectory = std::filesystem::current_path().wstring();  // Chuyển path thành wstring

    // Tạo đường dẫn file đích
    std::wstring destinationPath = currentDirectory + L"\\" + fileName;

    // Mở file nguồn và file đích
    std::ifstream src(filePath, std::ios::binary);
    if (!src.is_open()) {
        std::cerr << "Failed to open file for sending!" << std::endl;
        return;
    }

    std::ofstream dest(destinationPath, std::ios::binary);
    if (!dest.is_open()) {
        std::cerr << "Failed to open destination file!" << std::endl;
        return;
    }

    // Sao chép nội dung file nguồn vào file đích
    dest << src.rdbuf();  // Sử dụng rdbuf để sao chép toàn bộ nội dung

    std::cout << "File sent (copied to the current directory)!" << std::endl;
}


void sendFile2(const std::wstring& filePath, int clientSocket) {
    // Lấy tên file từ đường dẫn
    std::wstring fileNameW = filePath.substr(filePath.find_last_of(L"\\") + 1);
    std::string fileName(fileNameW.begin(), fileNameW.end());  // Chuyển wstring sang string

    // Gửi độ dài tên file
    int fileNameSize = fileName.size();
    send(clientSocket, (char*)&fileNameSize, sizeof(fileNameSize), 0);

    // Gửi tên file
    send(clientSocket, fileName.c_str(), fileNameSize, 0);

    // Mở file và gửi dữ liệu từng phần
    std::ifstream src(filePath, std::ios::binary);
    if (!src) {
        std::cerr << "Failed to open this file! " << std::endl;
        return;
    }

    src.seekg(0, std::ios::end);
    int fileSize = src.tellg();
    src.seekg(0, std::ios::beg);

    send(clientSocket, (char*)&fileSize, sizeof(fileSize), 0);

    const int bufferSize = 4096; // Kích thước khối dữ liệu (4KB mỗi lần gửi)
    char buffer[bufferSize];
    int totalBytesSent = 0;

    while (totalBytesSent < fileSize) {
        src.read(buffer, bufferSize);
        int bytesToSend = src.gcount();  // Số byte thực tế đọc được

        int bytesSent = 0;
        while (bytesSent < bytesToSend) {
            int sent = send(clientSocket, buffer + bytesSent, bytesToSend - bytesSent, 0);
            if (sent == -1) {
                std::cerr << "Failed to send data!" << std::endl;
                return;
            }
            bytesSent += sent;
        }

        totalBytesSent += bytesSent;
    }

    std::cout << "File sent to client successfully!" << std::endl;
}


// Hàm sao chép file ra Desktop và thông báo cho client
void copyFile(const std::wstring& filePath, int clientSocket) {
    // Lấy đường dẫn Desktop
    wchar_t desktopPath[MAX_PATH];
    if (SHGetFolderPathW(NULL, CSIDL_DESKTOP, NULL, 0, desktopPath) != S_OK) {
        std::cerr << "Failed to get Desktop path!" << std::endl;
        std::string message = "Failed to get Desktop path!";
        send(clientSocket, message.c_str(), message.size(), 0);
        return;
    }

    // Lấy tên file từ đường dẫn gốc
    std::wstring fileName = filePath.substr(filePath.find_last_of(L"\\") + 1);

    // Tạo đường dẫn mới cho file trên Desktop
    std::wstring destPath = std::wstring(desktopPath) + L"\\" + fileName;

    // Sao chép file
    if (CopyFileW(filePath.c_str(), destPath.c_str(), FALSE)) {
        std::cout << "File copied successfully to Desktop!" << std::endl;
        std::string message = "File copied successfully to Desktop!";
        send(clientSocket, message.c_str(), message.size(), 0);
    }
    else {
        std::cerr << "Failed to copy file!" << std::endl;
        std::string message = "Failed to copy file!";
        send(clientSocket, message.c_str(), message.size(), 0);
    }
}

