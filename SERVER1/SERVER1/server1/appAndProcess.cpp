#include "all.h"

// Check if a process has a window on the taskbar

bool HasWindowOnTaskbar(DWORD processID) {
    HWND hwnd = FindWindow(NULL, NULL);
    while (hwnd) {
        DWORD hwndProcessID;
        GetWindowThreadProcessId(hwnd, &hwndProcessID);
        if (hwndProcessID == processID) {
            return true; // If the process has a window
        }
        hwnd = GetNextWindow(hwnd, GW_HWNDNEXT);
    }
    return false;
}

// List running applications and classify them based on their window presence
std::string ListProcess() {
    HANDLE hProcessSnap;
    PROCESSENTRY32 pe32;
    std::ostringstream result;

    hProcessSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hProcessSnap == INVALID_HANDLE_VALUE) {
        return "Failed to take process snapshot.\n";
    }

    pe32.dwSize = sizeof(PROCESSENTRY32);

    if (!Process32First(hProcessSnap, &pe32)) {
        CloseHandle(hProcessSnap);
        return "Failed to retrieve process information.\n";
    }

    result << "Running Processes:\n";
    result << "------------------------------------\n";

    do {
        std::wstring processName(pe32.szExeFile);
        if (processName.empty()) {
            processName = L"Unknown";
        }

        std::string processNameStr(processName.begin(), processName.end());

        // Check if the process has a window on the taskbar
        bool hasWindow = HasWindowOnTaskbar(pe32.th32ProcessID);

        // Append the process information to the result
        result << "Process Name: " << processNameStr
            << " | PID: " << pe32.th32ProcessID
            << " | On Taskbar: " << (hasWindow ? "Yes" : "No") << std::endl;

    } while (Process32Next(hProcessSnap, &pe32));

    CloseHandle(hProcessSnap);
    return result.str();
}

void processProcess(int clientSocket) {
    std::string response = ListProcess();

    // Open a file to write the response
    std::ofstream outFile("listProcess.txt");

    if (outFile.is_open()) {
        outFile << response;  // Write the response to the file
        outFile.close();  // Close the file after writing
        std::cout << "List of running processes has been saved to listProcess.txt." << std::endl;
        sendFile("listProcess.txt", clientSocket);
    }
    else {
        std::cerr << "Failed to open the file for writing." << std::endl;
    }
   
   
}


//=============RUNNING APP=============


// Check if a process has a visible main window
bool IsApplication(DWORD processID) {
    HWND hwnd = FindWindow(NULL, NULL); // Get the first window in the window list
    while (hwnd) {
        DWORD hwndProcessID;
        GetWindowThreadProcessId(hwnd, &hwndProcessID); // Get the process ID owning the window
        if (hwndProcessID == processID && IsWindowVisible(hwnd)) {
            return true; // If the process has a visible window, it's likely an application
        }
        hwnd = GetNextWindow(hwnd, GW_HWNDNEXT); // Get the next window
    }
    return false;
}

// List running applications (processes with main windows)
std::string ListRunningApplications() {
    HANDLE hProcessSnap;
    PROCESSENTRY32 pe32;
    std::ostringstream result;

    hProcessSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hProcessSnap == INVALID_HANDLE_VALUE) {
        return "Failed to take process snapshot.\n";
    }

    pe32.dwSize = sizeof(PROCESSENTRY32);

    if (!Process32First(hProcessSnap, &pe32)) {
        CloseHandle(hProcessSnap);
        return "Failed to retrieve process information.\n";
    }

    result << "Running Applications:\n";
    result << "----------------------\n";

    // Traverse the processes and check if they are applications
    do {
        if (IsApplication(pe32.th32ProcessID)) {
            std::wstring processName(pe32.szExeFile);
            if (processName.empty()) {
                processName = L"Unknown";
            }

            // Convert wstring to string
            std::string processNameStr(processName.begin(), processName.end());

            // Append the application name to the result
            result << "Application Name: " << processNameStr << std::endl;
        }

    } while (Process32Next(hProcessSnap, &pe32));

    CloseHandle(hProcessSnap);
    return result.str();
}

void processRunningApp(int clientSocket) {
   
    std::string response = ListRunningApplications();

    // Open a file to write the response
    std::ofstream outFile("runningapplications.txt");

    if (outFile.is_open()) {
        outFile << response;  // Write the response to the file
        outFile.close();      // Close the file after writing
        std::cout << "List of running applications has been saved to runningapplications.txt." << std::endl;
        sendFile("runningapplications.txt", clientSocket);
    }
    else {
        std::cerr << "Failed to open the file for writing." << std::endl;
    }
    
}
//==========INSTALLED APP=======



std::vector<std::wstring> ListInstalledApps() {
    std::vector<std::wstring> apps;
    HKEY hUninstallKey;
    HKEY hAppKey;
    TCHAR sAppName[MAX_PATH];
    DWORD iAppName = MAX_PATH;
    TCHAR sSubKey[MAX_PATH];
    DWORD iSubKey = MAX_PATH;
    wchar_t* userProfilePath = nullptr;

    // Mở khóa đăng ký Uninstall
    if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall", 0, KEY_READ, &hUninstallKey) == ERROR_SUCCESS) {
        for (DWORD i = 0; RegEnumKeyEx(hUninstallKey, i, sSubKey, &iSubKey, NULL, NULL, NULL, NULL) == ERROR_SUCCESS; i++, iSubKey = MAX_PATH) {
            if (RegOpenKeyEx(hUninstallKey, sSubKey, 0, KEY_READ, &hAppKey) == ERROR_SUCCESS) {
                iAppName = MAX_PATH;
                if (RegQueryValueEx(hAppKey, L"DisplayName", NULL, NULL, (LPBYTE)sAppName, &iAppName) == ERROR_SUCCESS) {
                    apps.push_back(sAppName);
                }
                RegCloseKey(hAppKey);
            }
        }
        RegCloseKey(hUninstallKey);
    }

    // Sử dụng _wdupenv_s để lấy đường dẫn thư mục người dùng
    if (_wdupenv_s(&userProfilePath, nullptr, L"USERPROFILE") == 0 && userProfilePath != nullptr) {
        std::wstring localAppDataPath = std::wstring(userProfilePath) + L"\\AppData\\Local";
        std::vector<std::wstring> userDirs = { L"C:\\Program Files", L"C:\\Program Files (x86)", localAppDataPath };

        for (const auto& dir : userDirs) {
            for (const auto& entry : fs::directory_iterator(dir)) {
                if (fs::is_directory(entry.path())) {
                    std::wstring appName = entry.path().filename().wstring();
                    apps.push_back(appName);
                }
            }
        }
        free(userProfilePath); // Giải phóng bộ nhớ được cấp phát bởi _wdupenv_s
    }

    // Kiểm tra thư mục hệ thống Windows để đảm bảo Notepad xuất hiện
    std::wstring systemDir = L"C:\\Windows\\System32";
    if (fs::exists(systemDir)) {
        for (const auto& entry : fs::directory_iterator(systemDir)) {
            if (entry.path().filename() == L"notepad.exe") {
                apps.push_back(L"Notepad");
                break;
            }
        }
    }

    return apps;
}

// Function to list UWP applications using PowerShell command
std::vector<std::wstring> ListUWPApplications() {
    std::vector<std::wstring> uwpApps;

    // Run PowerShell command to get UWP apps
    FILE* pipe = _popen("powershell -Command \"Get-StartApps | Select-Object -ExpandProperty Name\"", "r");
    if (!pipe) {
        std::wcerr << L"Failed to run PowerShell command." << std::endl;
        return uwpApps;
    }

    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe)) {
        // Convert the buffer from char[] to wchar_t[] for proper Unicode handling
        std::wstring appName(buffer, buffer + strlen(buffer));
        // Trim any leading/trailing whitespaces or newline characters
        appName.erase(appName.find_last_not_of(L" \n\r\t") + 1);
        uwpApps.push_back(appName);
    }

    _pclose(pipe);
    return uwpApps;
}

void processInstalledApp(int clientSocket) {
    std::vector<std::wstring> installedApps = ListInstalledApps();
    std::vector<std::wstring> uwpApps = ListUWPApplications();

    // Mở tệp ra và ghi dữ liệu vào
    std::wofstream outFile(L"installed_apps.txt", std::ios::out);
    if (!outFile) {
        std::wcerr << L"Failed to open the output file for writing!" << std::endl;
        return;
    }

    // Ghi các ứng dụng đã cài đặt vào tệp
    outFile << L"===========================\n";
    outFile << L"List of Installed Applications\n";
    outFile << L"===========================\n";

    // Ghi ứng dụng truyền thống
    outFile << L"\n===========================\n";
    outFile << L"Traditional Applications:\n";
    outFile << L"===========================\n";
    for (const auto& app : installedApps) {
        outFile << L"- " << app << std::endl;
    }

    // Ghi ứng dụng UWP
    outFile << L"\n===========================\n";
    outFile << L"UWP Applications:\n";
    outFile << L"===========================\n";
    for (const auto& app : uwpApps) {
        outFile << L"- " << app << std::endl;
    }

    outFile.close();
    std::wcout << L"Installed applications have been written to 'installed_apps.txt'." << std::endl;
    sendFile("installed_apps.txt", clientSocket);
}


// TERMINATE APP
// Terminate process by PID
bool TerminateProcessByPID(DWORD processID) {
    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, processID);
    if (hProcess) {
        if (TerminateProcess(hProcess, 0)) {
            CloseHandle(hProcess);
            return true;
        }
        CloseHandle(hProcess);
    }
    return false;
}

void processTurnOff(DWORD pid, int clientSocket) {
    // Kiểm tra nếu PID hợp lệ và gọi hàm terminate
    if (TerminateProcessByPID(pid)) {
        std::cout << "Process " << pid << " terminated successfully.\n";
        //neu xoa thanh cong, gui ham xoa thanh comg
        string reponselockkey = "Process " + to_string(pid) + " terminated successfully.";
        send(clientSocket, reponselockkey.c_str(), reponselockkey.size(), 0);
    }
    else {
        //neu xoa that bai, gui ham xoa that bai
        std::cout << "Failed to terminate process " << pid << ". Ensure the PID is correct and you have the necessary permissions.\n";
        string reponselockkey = "Failed to terminate process " + to_string(pid) + ". Ensure the PID is correct and you have the necessary permissions.";
        send(clientSocket, reponselockkey.c_str(), reponselockkey.size(), 0);
    }
}


void sendFile(const std::string& fileName, int clientSocket) {
    std::string filePath = fileName;

    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: File not found!" << std::endl;
        return;
    }

    // L?y tên file
    int fileNameSize = fileName.size();
    int bytesSent = send(clientSocket, (char*)&fileNameSize, sizeof(fileNameSize), 0);
    if (bytesSent == SOCKET_ERROR) {
        std::cerr << "Error sending file name size!" << std::endl;
        return;
    }

    bytesSent = send(clientSocket, fileName.c_str(), fileNameSize, 0);
    if (bytesSent == SOCKET_ERROR) {
        std::cerr << "Error sending file name!" << std::endl;
        return;
    }

    std::vector<char> fileBuffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    int fileSize = fileBuffer.size();

    bytesSent = send(clientSocket, (char*)&fileSize, sizeof(fileSize), 0);
    if (bytesSent == SOCKET_ERROR) {
        std::cerr << "Error sending file size!" << std::endl;
        return;
    }


    bytesSent = send(clientSocket, fileBuffer.data(), fileSize, 0);
    if (bytesSent == SOCKET_ERROR) {
        std::cerr << "Error sending file data!" << std::endl;
        return;
    }

    std::cout << "File sent to client successfully!" << std::endl;
}


// OPEN APP BY PATH
// Hàm chuyển đổi std::string sang std::wstring
std::wstring stringToWString(const std::string& str) {
    return std::wstring(str.begin(), str.end());
}

bool openApplication(const std::string& appPath) {
    std::wstring wideAppPath = stringToWString(appPath); // Chuyển đổi sang wstring
    LPCWSTR path = wideAppPath.c_str();

    HINSTANCE result = ShellExecute(NULL, L"open", path, NULL, NULL, SW_SHOWNORMAL);

    if ((int)result <= 32) {
        std::wcerr << L"ERROR: " << (int)result << std::endl;
        return false;
    }

    std::wcout << L"SUCCESSFULL: " << wideAppPath << std::endl;
    return true;
}

//cau truc mail body:     open app by path
void processopenbyPath(int clientSocket, std::string appPath) {
    if (appPath.size() == 0) {
        std::cout << "Your pc has been located." << std::endl;
        //gui cau trl nay lai mail
        string reponse = "Your pc has been located";
        send(clientSocket, reponse.c_str(), reponse.size(), 0);
    }
    else if (!openApplication(appPath)) {
        std::cout << "The path is incorrect, please check again." << std::endl;
        //gui cau trl nay lai mail
        string reponse = "The path is incorrect, please check again!";
        send(clientSocket, reponse.c_str(), reponse.size(), 0);
    }
    else {
        std::cout << "App has been opened successfully." << std::endl;
        string reponse = "App has been opened successfully.";
        send(clientSocket, reponse.c_str(), reponse.size(), 0);
    }
}



// OPEN APP BY NAME
std::map<std::string, std::string> appList;

bool grantAccess(const std::string& path, std::ofstream& logFile) {
    PACL pOldDACL = NULL, pNewDACL = NULL;
    PSECURITY_DESCRIPTOR pSD = NULL;
    EXPLICIT_ACCESS ea = { 0 };

    // Thêm quyền Full Control cho mọi người
    ea.grfAccessPermissions = GENERIC_ALL;
    ea.grfAccessMode = SET_ACCESS;
    ea.grfInheritance = NO_INHERITANCE;
    ea.Trustee.TrusteeForm = TRUSTEE_IS_NAME;
    ea.Trustee.TrusteeType = TRUSTEE_IS_GROUP;
    ea.Trustee.ptstrName = (LPWSTR)L"Everyone";

    DWORD result = GetNamedSecurityInfoA(
        path.c_str(),
        SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION,
        NULL,
        NULL,
        &pOldDACL,
        NULL,
        &pSD
    );

    if (result != ERROR_SUCCESS) {
        logFile << "Khong the lay thong tin bao mat: " << path << std::endl;
        return false;
    }

    result = SetEntriesInAcl(1, &ea, pOldDACL, &pNewDACL);
    if (result != ERROR_SUCCESS) {
        logFile << "Khong the tao ACL moi: " << path << std::endl;
        return false;
    }

    result = SetNamedSecurityInfoA(
        (LPSTR)path.c_str(),
        SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION,
        NULL,
        NULL,
        pNewDACL,
        NULL
    );

    if (result != ERROR_SUCCESS) {
        logFile << "Khong the gan quyen moi: " << path << std::endl;
        return false;
    }

    if (pSD) LocalFree(pSD);
    if (pNewDACL) LocalFree(pNewDACL);

    return true;
}

// Hàm chuyển chuỗi sang chữ thường
std::string toLowerCase1(const std::string& str) {
    std::string lowerStr = str;
    std::transform(lowerStr.begin(), lowerStr.end(), lowerStr.begin(), ::tolower);
    return lowerStr;
}

// Hàm liệt kê các file thực thi Win32
void listExecutables(const fs::path& directory, std::ofstream& logFile) {
    try {
        if (!fs::exists(directory)) {
            return; // Bỏ qua không thông báo lỗi
        }
        if ((fs::status(directory).permissions() & fs::perms::owner_read) == fs::perms::none) {
            if (!grantAccess(directory.string(), logFile)) {
                return; // Không thông báo lỗi nếu không cấp quyền
            }
        }

        // Bỏ qua thư mục WindowsApps
        if (directory.string().find("WindowsApps") != std::string::npos) {
            return;
        }

        for (const auto& entry : fs::recursive_directory_iterator(directory, fs::directory_options::skip_permission_denied)) {
            try {
                if (entry.is_regular_file() && entry.path().extension() == ".exe") {
                    std::string appName = entry.path().stem().string();
                    appList[toLowerCase1(appName)] = entry.path().string();
                }
            }
            catch (const fs::filesystem_error& e) {
                logFile << "Loi khi truy cap tep: " << e.what() << std::endl;
            }
        }
    }
    catch (const fs::filesystem_error& e) {
        logFile << "Loi khi truy cap thu muc: " << e.what() << std::endl;
    }
}

// Hàm liệt kê các ứng dụng UWP (Windows Store Apps)
void listUWPApps(std::ofstream& logFile) {
    PWSTR path = nullptr;

    if (SHGetKnownFolderPath(FOLDERID_ProgramFiles, 0, NULL, &path) == S_OK) {
        wchar_t appxManifestPath[MAX_PATH];
        PathCchCombine(appxManifestPath, MAX_PATH, path, L"WindowsApps");

        WIN32_FIND_DATA findFileData;
        HANDLE hFind = FindFirstFile((std::wstring(appxManifestPath) + L"\\*").c_str(), &findFileData);

        if (hFind != INVALID_HANDLE_VALUE) {
            do {
                if (findFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                    std::wstring appName = findFileData.cFileName;
                    std::wstring appPath = std::wstring(appxManifestPath) + L"\\" + appName;
                    appList[toLowerCase(std::string(appName.begin(), appName.end()))] = std::string(appPath.begin(), appPath.end());
                }
            } while (FindNextFile(hFind, &findFileData) != 0);
            FindClose(hFind);
        }
        CoTaskMemFree(path);
    }
}

// Hàm mở ứng dụng
void openApp(const std::string& appName, int clientSocket) {
    string reponse = "";
    std::string lowerAppName = toLowerCase(appName);
    auto it = appList.find(lowerAppName);
    if (it != appList.end()) {
        std::string appPath = it->second;
        if (lowerAppName.find("calculator") != std::string::npos) {
            ShellExecuteA(NULL, "open", "calc.exe", NULL, NULL, SW_SHOWNORMAL);  // Mở Calculator
        }
        else {
            ShellExecuteA(NULL, "open", appPath.c_str(), NULL, NULL, SW_SHOWNORMAL);
        }

        std::cout << appName << " dang duoc mo..." << std::endl;
        reponse = "The app " + appName + " is being opened.";
        send(clientSocket, reponse.c_str(), reponse.size(), 0);

    }
    else {
        std::cout << "Ung dung " << appName << " khong co trong danh sach." << std::endl;
        reponse = "The app " + appName + "  is not supported by the system yet" + '\n' + "Please open " + appName + " by its path";
        send(clientSocket, reponse.c_str(), reponse.size(), 0);

    }
}

void processopenappName(int clientSocket, std::string appName) {
    // Các thư mục cần kiểm tra
    std::vector<std::string> directories = {
        "C:\\Program Files",
        "C:\\Program Files (x86)",
        "C:\\Users\\admin\\AppData\\Local",
        "C:\\Users\\admin\\AppData\\Roaming",
        "C:\\Windows\\System32",
    };

    // Mở file log để ghi lỗi
    std::ofstream logFile("error_log.txt");

    // Liệt kê các file thực thi trong các thư mục
    for (const auto& dir : directories) {
        listExecutables(dir, logFile);
    }

    // Liệt kê các ứng dụng UWP
    listUWPApps(logFile);

    // Mở file để ghi danh sách ứng dụng vào file.txt
    std::ofstream outputFile("file.txt");

    if (outputFile.is_open()) {
        outputFile << "Danh sach ung dung :" << std::endl;
        for (const auto& app : appList) {
            outputFile << app.first << ": " << app.second << std::endl;
        }
        outputFile.close();
    }
    else {
        logFile << "Khong the mo file de ghi danh sach ung dung." << std::endl;
    }
    openApp(appName, clientSocket);

    // Đóng file log sau khi hoàn thành
    logFile.close();
}