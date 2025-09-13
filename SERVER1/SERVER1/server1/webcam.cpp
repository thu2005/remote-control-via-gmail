#include "all.h"



void webcam(int clientSocket, int timeToDo) {
    // Mở camera
    cv::VideoCapture cap(0);
    if (!cap.isOpened()) {
        std::cerr << "Cannot open camera!" << std::endl;
        return;
    }

    // Lấy kích thước frame
    int frame_width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    int frame_height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));

    // Định nghĩa codec và mở file video
    std::string videoFileName = "webcam_video.mp4";
    cv::VideoWriter videoWriter(videoFileName, cv::VideoWriter::fourcc('M', 'P', '4', 'V'), 30, cv::Size(frame_width, frame_height));

    if (!videoWriter.isOpened()) {
        std::cerr << "Cannot open video file for writing!" << std::endl;
        return;
    }

    std::cout << "Recording video..." << std::endl;

    auto start_time = std::chrono::steady_clock::now();
    auto duration_limit = std::chrono::seconds(timeToDo);

    while (true) {
        cv::Mat frame;
        cap >> frame;
        if (frame.empty()) {
            std::cerr << "No frame received from camera!" << std::endl;
            break;
        }

        videoWriter.write(frame);
        cv::imshow("Camera Feed", frame);

        auto elapsed_time = std::chrono::steady_clock::now() - start_time;
        if (elapsed_time >= duration_limit) {
            std::cout << "Recording time is up!" << std::endl;
            break;
        }

        if (cv::waitKey(30) == 'q') break;
    }

    cap.release();
    videoWriter.release();
    cv::destroyAllWindows();

    std::cout << "Video recorded successfully. Sending file to client..." << std::endl;

    // Gửi file cho client
    std::ifstream file(videoFileName, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cerr << "Cannot open video file for sending!" << std::endl;
        return;
    }

    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    // Gửi kích thước file
    send(clientSocket, (char*)&fileSize, sizeof(fileSize), 0);

    // Gửi dữ liệu file
    char buffer[1024];
    while (file.read(buffer, sizeof(buffer))) {
        send(clientSocket, buffer, file.gcount(), 0);
    }

    if (file.gcount() > 0) {
        send(clientSocket, buffer, file.gcount(), 0);
    }

    file.close();
    std::cout << "File sent successfully!" << std::endl;
}
