#include "all.h"

// Hàm lấy độ phân giải màn hình
void GetScreenResolution(ScreenInfo& screenInfo) {
    DEVMODE devMode;
    EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &devMode);

    screenInfo.width = devMode.dmPelsWidth;
    screenInfo.height = devMode.dmPelsHeight;
}

// Hàm lấy CLSID của định dạng PNG
int GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num, size;
    ImageCodecInfo* pImageCodecInfo;
    GetImageEncodersSize(&num, &size);
    pImageCodecInfo = (ImageCodecInfo*)(malloc(size));
    GetImageEncoders(num, size, pImageCodecInfo);

    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[j].Clsid;
            free(pImageCodecInfo);
            return j;
        }
    }
    free(pImageCodecInfo);
    return -1;
}

// Hàm chụp màn hình
void CaptureScreen(int width, int height, const string& fileName) {
    // Khởi tạo GDI+
    ULONG_PTR gdiplusToken;
    GdiplusStartupInput gdiPlusStartupInput;
    GdiplusStartup(&gdiplusToken, &gdiPlusStartupInput, NULL);

    // Tạo đối tượng bitmap GDI+ để chứa ảnh chụp
    Bitmap* bitmap = new Bitmap(width, height, PixelFormat32bppRGB);

    // Tạo đối tượng DC (Device Context) cho màn hình
    HDC hdcScreen = GetDC(NULL); // Lấy DC của màn hình
    HDC hdcMemory = CreateCompatibleDC(hdcScreen); // DC dùng để lưu ảnh chụp

    // Tạo một bitmap tương thích với màn hình
    HBITMAP hBitmap = CreateCompatibleBitmap(hdcScreen, width, height);
    SelectObject(hdcMemory, hBitmap);

    // Sao chép hình ảnh từ màn hình vào bộ nhớ
    BitBlt(hdcMemory, 0, 0, width, height, hdcScreen, 0, 0, SRCCOPY);

    // Sử dụng Graphics từ GDI+ để sao chép từ HDC vào Bitmap
    Graphics* graphics = Graphics::FromImage(bitmap); // Sử dụng FromImage thay vì khởi tạo trực tiếp
    graphics->DrawImage(Bitmap::FromHBITMAP(hBitmap, NULL), 0, 0);

    // Lưu ảnh vào tệp tin PNG
    CLSID pngClsid;
    GetEncoderClsid(L"image/png", &pngClsid);
    bitmap->Save(L"screen_capture.png", &pngClsid, NULL);

    // Dọn dẹp
    DeleteObject(hBitmap);  // Giải phóng HBITMAP
    DeleteDC(hdcMemory);    // Giải phóng DC bộ nhớ
    ReleaseDC(NULL, hdcScreen);  // Giải phóng DC màn hình

    delete graphics;
    delete bitmap;

    // Kết thúc GDI+
    GdiplusShutdown(gdiplusToken);

    cout << "Screen captured and saved as 'screen_capture.png'" << endl;
}

void processScreenshot(int clientSocket) {
    // Khai báo cấu trúc lưu kích thước màn hình
    ScreenInfo screenInfo;

    // Gọi hàm để lấy độ phân giải màn hình
    GetScreenResolution(screenInfo);

    // Chụp màn hình với kích thước lấy được
    CaptureScreen(screenInfo.width, screenInfo.height, "screen_capture.png");


    // Mở tệp ảnh dưới dạng nhị phân
    std::ifstream imageFile("screen_capture.png", std::ios::binary);
    if (!imageFile) {
        std::cerr << "Failed to open image file!" << std::endl;
        return;
    }

    // Đọc toàn bộ tệp vào buffer
    std::vector<char> buffer(std::istreambuf_iterator<char>(imageFile), {});
    imageFile.close();

    // Gửi kích thước tệp ảnh
    size_t imageSize = buffer.size();
    send(clientSocket, reinterpret_cast<char*>(&imageSize), sizeof(imageSize), 0);

    // Gửi dữ liệu ảnh
    send(clientSocket, buffer.data(), buffer.size(), 0);
    
    std::cout << "Image sent successfully!" << std::endl;

}