#pragma once

#ifndef FUNCTION_H
#define FUNCTION_H
#include <gdiplus.h>
#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <chrono>
#include <unordered_set>
#include <unordered_map>
#include <mutex>
#include <condition_variable>
#include <regex>
#include <thread>
#include <opencv2/opencv.hpp>
#include <filesystem>  // Bao gồm thư viện filesystem
#include <cwchar>
#include <locale>
#include <codecvt>
#include <Shlobj.h>  // Để lấy đường dẫn Desktop
#include <tlhelp32.h>
#include <cstdio>
#include <map>
#include <algorithm>
#include <PathCch.h> 
#include <aclapi.h> 
#pragma comment(lib, "Pathcch.lib") // Liên kết thư viện Pathcch.lib

#include <sstream>
#include <psapi.h>
#pragma comment(lib, "psapi.lib") // Link PSAPI library

#include <exception>

#pragma comment (lib, "gdiplus.lib")
using namespace Gdiplus;
using namespace cv;
using namespace std;
namespace fs = std::filesystem;

//===============SCREENSHOT=================
struct ScreenInfo {
    int width;
    int height;
};

void GetScreenResolution(ScreenInfo& screenInfo);
int GetEncoderClsid(const WCHAR* format, CLSID* pClsid);
void CaptureScreen(int width, int height, const string& fileName);
void processScreenshot(int clientSocket);


//===============KEYLOGGER=================

void keyPressHandler(int clientSocket, int timeToDo);

//===========keyboardlock=======
LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
void processkeyboardLock(int clientSocket, int& time);


//===============WEBCAM=================
void webcam(int clientSocket, int timeToDo);

//===============COPY DELETE SEND FILE============
std::wstring convertToWString(const std::string& input);
std::string escapeBackslashes(const std::string& input);
bool fileExists(const std::wstring& filePath);
bool deleteFile(int clientSocket, const std::wstring& filePath);
void sendFile(const std::wstring& filePath);
void sendFile2(const std::wstring& filePath, int clientSocket);
void copyFile(const std::wstring& filePath, int clientSocket);


//=============SHUTDOWN AND RESET=========
void processShutdown();
void processReset();

//=============PROCESS===========
void sendFile(const std::string& fileName, int clientSocket);
std::string ListProcess();
bool HasWindowOnTaskbar(DWORD processID);
void processProcess(int clientSocket);

//==========RUNNING APP===
bool IsApplication(DWORD processID);
std::string ListRunningApplications();
void processRunningApp(int clientSocket);

//=========INSTALLED APP===
std::vector<std::wstring> ListInstalledApps();
std::vector<std::wstring> ListUWPApplications();
void processInstalledApp(int clientSocket);

void sendFile(const std::string& fileName, int clientSocket);

//===========TURN OFF APP============
bool TerminateProcessByPID(DWORD processID);
void processTurnOff(DWORD pid, int clientSocket);

//===========OPEN APP================
std::wstring stringToWString(const std::string& str);
bool openApplication(const std::string& appPath);
void processopenbyPath(int clientSocket, std::string appPath);

bool grantAccess(const std::string& path, std::ofstream& logFile);
std::string toLowerCase1(const std::string& str);
void listExecutables(const fs::path& directory, std::ofstream& logFile);
void listUWPApps(std::ofstream& logFile);
void openApp(const std::string& appName, int clientSocket);
void processopenappName(int clientSocket, std::string appName);

//===========DISCONNECT==============
void processDisconnect(int clientSocket);
#endif

