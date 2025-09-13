#include "all.h"

// Khai báo hook handle toàn cục
HHOOK keyboardHook;

// Hàm xử lý các sự kiện bàn phím
LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    // Nếu nCode == HC_ACTION, có nghĩa là có sự kiện bàn phím
    if (nCode == HC_ACTION) {
        // Chặn mọi phím được nhấn
        return 1;  // Trả về 1 để ngừng xử lý phím
    }
    return CallNextHookEx(keyboardHook, nCode, wParam, lParam);  // Chuyển tiếp sự kiện đến hook tiếp theo
}
void processkeyboardLock(int clientSocket, int &time) {
    std::cout << "Lock the keyboard for 10 seconds..." << std::endl;

    // Cài đặt hook bàn phím để chặn các phím
    keyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardProc, NULL, 0);
    if (keyboardHook == NULL) {
        std::cerr << "Unable to install the hook." << std::endl;
    }
    // Chạy vòng lặp message để giữ hook hoạt động
    MSG msg;
    std::cout << "The keyboard is locked. Please wait for "<<time<<"  seconds..." << std::endl;

    // Đợi x giây và chặn bàn phím
    DWORD startTime = GetTickCount();  // Thời gian bắt đầu
    string reponselockkey = "The keyboard is locked for " + to_string(time);
    send(clientSocket, reponselockkey.c_str(), reponselockkey.size(), 0);
    while (GetTickCount() - startTime < time*1000) {
        // Sử dụng PeekMessage thay vì GetMessage để tránh đứng khi không có sự kiện
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        Sleep(100);  // Chờ một chút trước khi kiểm tra lại
    }

    // Hủy hook sau khi hết thời gian
    UnhookWindowsHookEx(keyboardHook);
    std::cout << "The keyboard has been unlocked." << std::endl;
    string reponse1 = "The keyboard has been unlocked.";
    send(clientSocket, reponse1.c_str(), reponse1.size(), 0);

}
