#include "all.h"

// Get access_token

// Callback function to capture the response from the server
size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

std::string getAccessToken(const std::string& code, const std::string& clientId, const std::string& clientSecret, const std::string& redirectUri) {
    CURL* curl;
    CURLcode res;
    std::string response;

    // Set up the data for the POST request
    std::string data = "code=" + code +
        "&client_id=" + clientId +
        "&client_secret=" + clientSecret +
        "&redirect_uri=" + redirectUri +
        "&grant_type=authorization_code";

    // Initialize curl
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, "https://oauth2.googleapis.com/token");
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, data.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        // Perform the request
        res = curl_easy_perform(curl);

        // Check for errors
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }

        // Clean up
        curl_easy_cleanup(curl);
    }

    curl_global_cleanup();

    // Parse JSON response
    Json::CharReaderBuilder reader;
    Json::Value root;
    std::istringstream s(response);
    if (Json::parseFromStream(reader, s, &root, nullptr)) {
        return root["access_token"].asString();
    }
    else {
        std::cerr << "Failed to parse the JSON response!" << std::endl;
        return "";
    }
}

std::string getAccessTokenFromRefreshToken(const std::string& client_id, const std::string& client_secret, const std::string& refresh_token) {
    CURL* curl;
    CURLcode res;
    std::string response_data;

    // Initialize curl
    curl = curl_easy_init();
    if (curl) {
        // Set URL for the token endpoint
        curl_easy_setopt(curl, CURLOPT_URL, "https://oauth2.googleapis.com/token");

        // Set the content type header
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/x-www-form-urlencoded");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

        // Prepare the POST data
        std::string post_data = "client_id=" + client_id + "&client_secret=" + client_secret +
            "&refresh_token=" + refresh_token + "&grant_type=refresh_token";
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_data.c_str());

        // Set callback function to handle the response
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);

        // Perform the request
        res = curl_easy_perform(curl);

        // Check if the request was successful
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
            curl_slist_free_all(headers);
            curl_easy_cleanup(curl);
            return "";
        }
        else {
            try {
                // Parse the JSON response
                json jsonResponse = json::parse(response_data);

                // Extract and return the access_token
                if (jsonResponse.contains("access_token")) {
                    return jsonResponse["access_token"].get<std::string>();
                }
                else {
                    std::cerr << "Error: access_token not found in response" << std::endl;
                    std::cerr << "Response: " << response_data << std::endl;
                    curl_slist_free_all(headers);
                    curl_easy_cleanup(curl);
                    return "";
                }
            }
            catch (const json::exception& e) {
                std::cerr << "Error parsing JSON response: " << e.what() << std::endl;
                std::cerr << "Response: " << response_data << std::endl;
                curl_slist_free_all(headers);
                curl_easy_cleanup(curl);
                return "";
            }
        }

        // Cleanup
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
    return "";
}

// Hàm kiểm tra xem access token có hợp lệ không
bool isAccessTokenValid(const std::string& access_token) {
    CURL* curl;
    CURLcode res;
    std::string response;

    // URL để kiểm tra tính hợp lệ của access token
    std::string url = "https://www.googleapis.com/oauth2/v1/tokeninfo?access_token=" + access_token;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        // Thiết lập URL cho yêu cầu GET
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());

        // Thiết lập callback function để nhận phản hồi từ API
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        // Gửi yêu cầu
        res = curl_easy_perform(curl);

        // Kiểm tra kết quả yêu cầu
        if (res == CURLE_OK) {
            std::cout << "Response: " << response << std::endl;

            // Phân tích phản hồi JSON
            Json::CharReaderBuilder readerBuilder;
            Json::Value root;
            std::string errs;

            // Phân tích JSON từ response
            std::istringstream s(response);
            if (Json::parseFromStream(readerBuilder, s, &root, &errs)) {
                // Kiểm tra xem response có thông tin hợp lệ không
                if (root.isMember("error")) {
                    // Nếu có trường "error", nghĩa là token không hợp lệ
                    std::cerr << "Error: " << root["error"].asString() << std::endl;
                    return false;
                }
                else {
                    // Nếu không có lỗi, nghĩa là token hợp lệ
                    std::cout << "Token is valid!" << std::endl;
                    return true;
                }
            }
            else {
                std::cerr << "Error parsing JSON: " << errs << std::endl;
            }
        }
        else {
            std::cerr << "cURL Error: " << curl_easy_strerror(res) << std::endl;
        }

        // Giải phóng tài nguyên
        curl_easy_cleanup(curl);
    }

    curl_global_cleanup();
    return false;
}


//=================== DEMO FINAL ====================

// Hàm lấy chi tiết email
std::string getEmailDetailss(const std::string& emailId, const std::string& access_token) {
    std::string url = "https://www.googleapis.com/gmail/v1/users/me/messages/" + emailId;

    CURL* curl = curl_easy_init();
    CURLcode res;
    std::string response;

    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + access_token).c_str());

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        res = curl_easy_perform(curl);
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        if (res != CURLE_OK) {
            std::cerr << "Failed to get email details: " << curl_easy_strerror(res) << std::endl;
        }
    }

    return response;
}


// Hàm in ra nội dung của email mới nhất
void printLatestEmailData(const std::string& access_token) {
    CURL* curl;
    CURLcode res;
    std::string response;

    std::string url = "https://www.googleapis.com/gmail/v1/users/me/messages";
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + access_token).c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        res = curl_easy_perform(curl);
        if (res == CURLE_OK) {
            Json::Value root;
            Json::Reader reader;
            if (reader.parse(response, root) && root.isMember("messages") && root["messages"].size() > 0) {
                std::string emailId = root["messages"][0]["id"].asString();
                std::cout << "Found new email with ID: " << emailId << std::endl;

                std::string emailDetails = getEmailDetailss(emailId, access_token);
                size_t data_start = emailDetails.find("\"data\": \"") + 9;
                if (data_start != std::string::npos) {
                    size_t data_end = emailDetails.find("\"", data_start);
                    std::string base64_data = emailDetails.substr(data_start, data_end - data_start);
                    printDecodedEmailBody(base64_data);
                }
                else {
                    std::cerr << "No 'data' field found in email body." << std::endl;
                }
            }
            else {
                std::cerr << "No new emails found." << std::endl;
            }
        }
        else {
            std::cerr << "cURL Error: " << curl_easy_strerror(res) << std::endl;
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }

    curl_global_cleanup();
}



// Hàm làm sạch body email, loại bỏ các ký tự ngắt dòng không mong muốn.
std::string cleanEmailBody(const std::string& body) {
    std::string cleanedBody = body;

    // Loại bỏ tất cả các ký tự \r (carriage return) và \n (new line)
    cleanedBody.erase(std::remove(cleanedBody.begin(), cleanedBody.end(), '\r'), cleanedBody.end());
    cleanedBody.erase(std::remove(cleanedBody.begin(), cleanedBody.end(), '\n'), cleanedBody.end());

    // Trả về nội dung email đã làm sạch
    return cleanedBody;
}

// Hàm tách địa chỉ email từ chuỗi "From"
std::string extractEmailAddress(const std::string& fromHeader) {
    std::regex emailRegex(R"(([\w\.-]+@[\w\.-]+\.\w+))");
    std::smatch match;

    if (std::regex_search(fromHeader, match, emailRegex)) {
        return match.str(0); // Trả về địa chỉ email đầu tiên tìm thấy
    }

    return ""; // Trả về chuỗi rỗng nếu không tìm thấy
}



nlohmann::json getLatestEmailData2(const std::string& accessToken) {
    CURL* curl;
    CURLcode res;
    std::string response;

    std::string url = "https://www.googleapis.com/gmail/v1/users/me/messages";
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + accessToken).c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        res = curl_easy_perform(curl);
        if (res == CURLE_OK) {
            Json::Value root;
            Json::Reader reader;
            if (reader.parse(response, root) && root.isMember("messages") && root["messages"].size() > 0) {
                std::string emailId = root["messages"][0]["id"].asString();
                std::cout << "Found new email with ID: " << emailId << std::endl;

                // Lấy chi tiết email
                std::string emailDetails = getEmailDetailss(emailId, accessToken);
                Json::Value emailJson;
                Json::Reader readerDetails;

                // Parse email details JSON
                if (readerDetails.parse(emailDetails, emailJson)) {
                    // In toàn bộ email JSON để kiểm tra dữ liệu thô
                   // std::cout << "Full mail JSON: " << emailJson.toStyledString() << std::endl;
                    std::string subject;
                    std::string body;
                    std::string senderEmail;

                    // Kiểm tra account mail của người gửi
                    if (emailJson.isMember("payload") && emailJson["payload"].isMember("headers")) {
                        for (const auto& header : emailJson["payload"]["headers"]) {
                            if (header["name"].asString() == "From") {
                                std::string fromHeader = header["value"].asString();
                                senderEmail = extractEmailAddress(fromHeader); // Lấy địa chỉ email
                                break;
                            }
                        }
                    }

                    // Kiểm tra tiêu đề email
                    if (emailJson.isMember("payload") && emailJson["payload"].isMember("headers")) {
                        for (const auto& header : emailJson["payload"]["headers"]) {
                            if (header["name"].asString() == "Subject") {
                                subject = header["value"].asString();
                                break;
                            }
                        }
                    }

                    // Kiểm tra phần snippet trước tiên vì nó chứa nội dung tóm tắt email.
                    if (emailJson.isMember("snippet")) {
                        body = emailJson["snippet"].asString();
                        std::string decodedSnippet = decodeAndKeepUtf8(body);
                        body = decodedSnippet;
                        std::cout << "Snippet content: " << body << std::endl;
                    }

                    else {
                        // Kiểm tra phần body của email
                        if (emailJson.isMember("payload") && emailJson["payload"].isMember("body")) {
                            if (emailJson["payload"]["body"].isMember("data")) {
                                // Nếu body là mã hóa base64
                                std::string encodedBody = emailJson["payload"]["body"]["data"].asString();
                                std::string standard_base64 = convertToStandardBase64(encodedBody);
                                std::vector<unsigned char> decoded_data = Base64Decode(standard_base64.c_str());
                                body = convertToUTF8(decoded_data);
                            }
                            else {
                                // Nếu body không có mã hóa, có thể là text thuần
                                body = emailJson["payload"]["body"]["text"].asString();
                            }
                        }

                        if (emailJson.isMember("payload") && emailJson["payload"].isMember("parts")) {
                            std::string tempBody; // Dùng biến tạm thời để chứa nội dung
                            bool decodedOnce = false; // Cờ đánh dấu việc đã giải mã hay chưa

                            for (const auto& part : emailJson["payload"]["parts"]) {
                                if (part.isMember("body") && part["body"].isMember("data")) {
                                    std::string partEncodedBody = part["body"]["data"].asString();

                                    // Kiểm tra nếu đã giải mã lần đầu
                                    if (!decodedOnce) {
                                        std::string partBase64 = convertToStandardBase64(partEncodedBody);
                                        std::vector<unsigned char> partDecodedData = Base64Decode(partBase64.c_str());
                                        tempBody += convertToUTF8(partDecodedData); // Thêm phần vào tempBody
                                        decodedOnce = true; // Đánh dấu đã giải mã một lần
                                    }
                                }
                            }

                            // Làm sạch nội dung tạm thời nếu cần
                            body = cleanEmailBody(tempBody);  // Chuyển tempBody vào body sau khi đã làm sạch
                        }
                    }


                    // Trả về thông tin email dưới dạng JSON
                    nlohmann::json result = {
                        {"subject", subject},
                        {"body", body},
                        { "senderEmail", senderEmail }
                    };

                    return result;
                }
                else {
                    std::cerr << "Error parsing email details" << std::endl;
                }
            }
            else {
                std::cerr << "No new emails found." << std::endl;
            }
        }
        else {
            std::cerr << "cURL Error: " << curl_easy_strerror(res) << std::endl;
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }

    curl_global_cleanup();

    return {};  // Trả về đối tượng JSON rỗng nếu có lỗi
}


// Hàm xử lý logic mail
void processMail(const nlohmann::json& mailJson, const std::string& accessToken, int clientSocket, bool& flag) {
    // Lấy tiêu đề
    std::string subject2;
    if (mailJson.contains("subject") && mailJson["subject"].is_string()) {
        subject2 = mailJson["subject"];
    }


    if (mailJson.contains("subject") && subject2.substr(0, 13) == "[MMT-request]" && subject2.length() == 20) {
        // Kiểm tra nội dung mail
        // Chia các trường hợp body mail để gửi cho server làm việc và gửi lại cho người dùng

        // Gửi phản hồi
        std::string subject = "[MMT-response]";
        std::string password = subject2.substr(14, 6);

        // Lấy recipient
        std::string recipient;
        if (mailJson.contains("senderEmail") && !mailJson["senderEmail"].is_null()) {
            recipient = mailJson["senderEmail"];
        }
        else {
            std::cerr << "Error: senderEmail is missing or null!" << std::endl;
        }


        int check = 0;
        std::vector<std::pair<std::string, std::string>> accounts = readAccountsFromFile("accounts.txt");
        if (subject2.substr(0, 13) == "[MMT-request]" && subject2.length() == 20) {
            processUsers(accounts, clientSocket, recipient, password, check, accessToken, subject2);
        }

        if (check == 1) {
            // TEST
            if (mailJson.contains("body") && mailJson["body"] == "send mail") {
                std::cout << "Command received: send mail" << std::endl;
                send(clientSocket, "send mail", strlen("send mail"), 0);

                // Nhận kết quả từ Server
                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string body = response;
                sendEmail(accessToken, recipient, subject, body);
            }

            // HELP
            else if (mailJson.contains("body") && mailJson["body"] == "help") {
                std::string body = mailJson["body"];
                std::cout << "Command received: " << body << std::endl;

                // Gửi help trực tiếp cho người dùng (không cần thông qua server)
                sendMailWithEmbeddedImage2(accessToken, recipient, subject, "", "help.png");

            }

            // SCREENSHOT
            else if (mailJson.contains("body") && mailJson["body"] == "screenshot") {
                std::cout << "Command received: screenshot" << std::endl;
                send(clientSocket, "screenshot", strlen("screenshot"), 0);

                // Nhận kích thước tệp ảnh
                size_t imageSize;
                int bytesReceived = recv(clientSocket, reinterpret_cast<char*>(&imageSize), sizeof(imageSize), 0);
                if (bytesReceived <= 0) {
                    std::cerr << "Failed to receive image size!" << std::endl;
                    return;
                }

                // Nhận dữ liệu tệp ảnh
                std::vector<char> buffer(imageSize);
                size_t totalBytesReceived = 0;

                while (totalBytesReceived < imageSize) {
                    bytesReceived = recv(clientSocket, buffer.data() + totalBytesReceived, imageSize - totalBytesReceived, 0);

                    if (bytesReceived <= 0) {
                        std::cerr << "Failed to receive image data or connection lost!" << std::endl;
                        return;
                    }

                    totalBytesReceived += bytesReceived;
                }

                std::cout << "Received " << totalBytesReceived << " bytes out of " << imageSize << "." << std::endl;

                // Gửi email với ảnh đính kèm
                sendMailWithAttachment(accessToken, recipient, subject, "Screenshot is successfully!", buffer);
            }

            // KEY LOGGER
            else if (mailJson.contains("body") && std::regex_match(std::string(mailJson["body"]), std::regex(R"(keylogger-\d+s)"))) {
                std::string body = mailJson["body"];
                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);

                // Nhận kết quả từ Server
                char response[1024] = { 0 }; // Khởi tạo bộ đệm với giá trị 0
                int bytesReceived = recv(clientSocket, response, sizeof(response) - 1, 0); // -1 để chừa chỗ cho null-terminator
                std::vector<char> fileData;
                std::cout << "Byte Received: " << bytesReceived << std::endl;
                if (bytesReceived > 0) {
                    response[bytesReceived] = '\0'; // Đảm bảo chuỗi kết thúc bằng null
                    std::cout << response << std::endl; // Hiển thị dữ liệu nhận được

                    if (std::string(response) == "0") {
                        const char* noKeyloggerMessage = "No keys were pressed.";
                        fileData = std::vector<char>(noKeyloggerMessage, noKeyloggerMessage + strlen(noKeyloggerMessage));
                    }
                    else {
                        // Chuyển dữ liệu nhận được thành std::vector<char>
                        fileData = std::vector<char>(response, response + bytesReceived);
                    }
                }
                else if (bytesReceived == 0) {
                    const char* noKeyloggerMessage = "No keys were pressed.";
                    fileData = std::vector<char>(noKeyloggerMessage, noKeyloggerMessage + strlen(noKeyloggerMessage));
                }

                sendMailWithAttachmentTxt(accessToken, recipient, subject, "Email with key logger sent successfully!", fileData);

            }

            // LOCK KEYBOARD
            else if (mailJson.contains("body") && std::regex_match(std::string(mailJson["body"]), std::regex(R"(lock keyboard-\d+s)"))) {
                std::string body = mailJson["body"];
                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);

                // Nhận kết quả từ Server

                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string body2 = response;
                sendEmail(accessToken, recipient, subject, body2);

                char response3[1024] = { 0 };
                recv(clientSocket, response3, sizeof(response3) - 1, 0);
                std::cout << response3 << std::endl;
                std::string body3 = response3;
                sendEmail(accessToken, recipient, subject, body3);
            }

            // WEBCAM
            else if (mailJson.contains("body") && std::regex_match(std::string(mailJson["body"]), std::regex(R"(webcam-\d+s)"))) {
                std::string body = mailJson["body"];
                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);


                // Nhận kết quả từ server
                std::vector<char> videoBuffer;

                // Nhận kích thước file từ server
                std::streamsize fileSize = 0;
                int bytesReceived = recv(clientSocket, (char*)&fileSize, sizeof(fileSize), 0);
                if (bytesReceived <= 0) {
                    std::cerr << "Failed to receive file size!" << std::endl;
                    return;
                }

                std::cout << "Receiving video file of size: " << fileSize << " bytes." << std::endl;

                char buffer[1024];
                std::streamsize totalBytesReceived = 0;

                // Nhận dữ liệu và lưu vào videoBuffer
                while (totalBytesReceived < fileSize) {
                    int bytes = recv(clientSocket, buffer, sizeof(buffer), 0);
                    if (bytes <= 0) {
                        std::cerr << "Error receiving file data!" << std::endl;
                        break;
                    }

                    videoBuffer.insert(videoBuffer.end(), buffer, buffer + bytes);
                    totalBytesReceived += bytes;
                }

                if (totalBytesReceived == fileSize) {
                    std::cout << "Video file received successfully!" << std::endl;

                    // Gửi email với tệp video đã nhận được
                    sendMailWithAttachmentVideo(accessToken, recipient, subject, "Webcam video sent successfully!", videoBuffer);
                    std::cout << "Email sent successfully!" << std::endl;
                }
                else {
                    std::cerr << "File received is incomplete!" << std::endl;
                }

            }

            // DELETE FILE
            else if ((mailJson.contains("snippet") && std::regex_match(mailJson["snippet"].get<std::string>(), std::regex(R"(delete file\s+\"(.+)\"$)"))) ||
                (mailJson.contains("body") && std::regex_match(mailJson["body"].get<std::string>(), std::regex(R"(delete file\s+\"(.+)\"$)")))) {

                std::string body;

                // Ưu tiên lấy từ snippet trước
                if (mailJson.contains("snippet")) {
                    body = mailJson["snippet"].get<std::string>();
                }
                else if (mailJson.contains("body")) {
                    body = mailJson["body"].get<std::string>();
                }

                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);

                // Nhận kết quả từ Server
                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string res = response;
                sendEmail(accessToken, recipient, subject, res);


            }

            // SEND FILE
            else if ((mailJson.contains("snippet") && std::regex_match(mailJson["snippet"].get<std::string>(), std::regex(R"(send file\s+\"(.+)\"$)"))) ||
                (mailJson.contains("body") && std::regex_match(mailJson["body"].get<std::string>(), std::regex(R"(send file\s+\"(.+)\"$)")))) {

                std::string body;

                // Ưu tiên lấy từ snippet trước
                if (mailJson.contains("snippet")) {
                    body = mailJson["snippet"].get<std::string>();
                }
                else if (mailJson.contains("body")) {
                    body = mailJson["body"].get<std::string>();
                }

                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);


                // Nhận kết quả từ server
                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string res = response;
                if (res == "File does not exist!")
                    sendEmail(accessToken, recipient, subject, res);
                else {
                    std::vector<char> fileBuffer;

                    // Nhận độ dài tên file
                    int fileNameSize;
                    recv(clientSocket, (char*)&fileNameSize, sizeof(fileNameSize), 0);

                    // Nhận tên file
                    std::string fileName;
                    std::vector<char> fileNameBuffer(fileNameSize);
                    recv(clientSocket, fileNameBuffer.data(), fileNameSize, 0);
                    fileName = std::string(fileNameBuffer.begin(), fileNameBuffer.end());

                    // Nhận kích thước file
                    int fileSize;
                    recv(clientSocket, (char*)&fileSize, sizeof(fileSize), 0);

                    // Nhận dữ liệu file theo từng khối
                    const int bufferSize = 4096;  // Kích thước khối dữ liệu (4KB)
                    int totalBytesReceived = 0;
                    fileBuffer.resize(fileSize);

                    while (totalBytesReceived < fileSize) {
                        int bytesToReceive = std::min(bufferSize, fileSize - totalBytesReceived);
                        int bytesReceived = recv(clientSocket, fileBuffer.data() + totalBytesReceived, bytesToReceive, 0);
                        if (bytesReceived == -1 || bytesReceived == 0) {
                            std::cerr << "Failed to receive data!" << std::endl;
                            break;
                        }
                        totalBytesReceived += bytesReceived;
                    }

                    if (totalBytesReceived == fileSize) {
                        std::cout << "File received successfully: " << fileName << std::endl;
                    }
                    else {
                        std::cerr << "File received partially!" << std::endl;
                    }

                    // Gửi email với file nhận được
                    sendMailWithAttachment3(accessToken, recipient, subject, "Sent file successfully", fileName, fileBuffer);

                }


            }

            // COPY FILE
            else if ((mailJson.contains("snippet") && std::regex_match(mailJson["snippet"].get<std::string>(), std::regex(R"(copy file\s+\"(.+)\"$)"))) ||
                (mailJson.contains("body") && std::regex_match(mailJson["body"].get<std::string>(), std::regex(R"(copy file\s+\"(.+)\"$)")))) {

                std::string body;

                // Ưu tiên lấy từ snippet trước
                if (mailJson.contains("snippet")) {
                    body = mailJson["snippet"].get<std::string>();
                }
                else if (mailJson.contains("body")) {
                    body = mailJson["body"].get<std::string>();
                }

                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);

                // Nhận kết quả từ server
                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string res = response;
                if (res == "File does not exist!")
                    sendEmail(accessToken, recipient, subject, res);
                else {
                    char response[1024] = { 0 };
                    recv(clientSocket, response, sizeof(response) - 1, 0);
                    std::cout << response << std::endl;
                    std::string res = response;
                    sendEmail(accessToken, recipient, subject, res);
                }
            }


            // SHUT DOWN
            else if (mailJson.contains("body") && mailJson["body"] == "shutdown") {
                std::cout << "Command received: shutdown" << std::endl;
                send(clientSocket, "shutdown", strlen("shutdown"), 0);
                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string body = response;
                sendEmail(accessToken, recipient, subject, body);
            }

            // RESET
            else if (mailJson.contains("body") && mailJson["body"] == "reset") {
                std::cout << "Command received: reset" << std::endl;
                send(clientSocket, "reset", strlen("reset"), 0);

                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string body = response;
                sendEmail(accessToken, recipient, subject, body);
            }

            // LIST RUNNING PROCESS
            else if (mailJson.contains("body") && mailJson["body"] == "list running process") {

                std::cout << "Command received: list running process" << std::endl;
                send(clientSocket, "list running process", strlen("list running process"), 0);

                int fileNameSize;
                int bytesReceived = recv(clientSocket, (char*)&fileNameSize, sizeof(fileNameSize), 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file name size!" << std::endl;
                    return;
                }

                // Nhận tên file
                char* fileNameBuffer = new char[fileNameSize + 1]; // +1 để thêm ký tự kết thúc chuỗi '\0'
                bytesReceived = recv(clientSocket, fileNameBuffer, fileNameSize, 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file name!" << std::endl;
                    delete[] fileNameBuffer;
                    return;
                }

                fileNameBuffer[fileNameSize] = '\0'; // Đảm bảo kết thúc chuỗi hợp lệ
                std::string fileName(fileNameBuffer);

                std::cout << "Received file name: " << fileName << std::endl;

                // Nhận kích thước file
                int fileSize;
                bytesReceived = recv(clientSocket, (char*)&fileSize, sizeof(fileSize), 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file size!" << std::endl;
                    delete[] fileNameBuffer;
                    return;
                }

                // Nhận dữ liệu file
                char* fileBuffer = new char[fileSize];
                bytesReceived = recv(clientSocket, fileBuffer, fileSize, 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file data!" << std::endl;
                    delete[] fileNameBuffer;
                    delete[] fileBuffer;
                    return;
                }
                std::vector<char> fileData(fileBuffer, fileBuffer + fileSize);

                sendMailWithAttachment2(accessToken, recipient, subject, "Email with list process sent successfully!", fileData, "listprocess.txt");
                delete[] fileNameBuffer;
                delete[] fileBuffer;

            }

            // LIST RUNNING APP
            else if (mailJson.contains("body") && mailJson["body"] == "list running app") {

                std::cout << "Command received: list running app" << std::endl;
                send(clientSocket, "list running app", strlen("list running app"), 0);

                int fileNameSize;
                int bytesReceived = recv(clientSocket, (char*)&fileNameSize, sizeof(fileNameSize), 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file name size!" << std::endl;
                    return;
                }

                // Nhận tên file
                char* fileNameBuffer = new char[fileNameSize + 1]; // +1 để thêm ký tự kết thúc chuỗi '\0'
                bytesReceived = recv(clientSocket, fileNameBuffer, fileNameSize, 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file name!" << std::endl;
                    delete[] fileNameBuffer;
                    return;
                }

                fileNameBuffer[fileNameSize] = '\0'; // Đảm bảo kết thúc chuỗi hợp lệ
                std::string fileName(fileNameBuffer);

                std::cout << "Received file name: " << fileName << std::endl;

                // Nhận kích thước file
                int fileSize;
                bytesReceived = recv(clientSocket, (char*)&fileSize, sizeof(fileSize), 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file size!" << std::endl;
                    delete[] fileNameBuffer;
                    return;
                }

                // Nhận dữ liệu file
                char* fileBuffer = new char[fileSize];
                bytesReceived = recv(clientSocket, fileBuffer, fileSize, 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file data!" << std::endl;
                    delete[] fileNameBuffer;
                    delete[] fileBuffer;
                    return;
                }
                std::vector<char> fileData(fileBuffer, fileBuffer + fileSize);
                //chua doi ten file
                //sendMailWithAttachmentTxt2(accessToken, recipient, subject, "Email with list running app sent successfully!", fileData);

                sendMailWithAttachment2(accessToken, recipient, subject, "Email with list running app sent successfully!", fileData, "listrunningapp.txt");
                delete[] fileNameBuffer;
                delete[] fileBuffer;
            }

            // LIST INSTALLED APP
            else if (mailJson.contains("body") && mailJson["body"] == "list installed app") {

                std::cout << "Command received: list installed app" << std::endl;
                send(clientSocket, "list installed app", strlen("list installed app"), 0);

                int fileNameSize;
                int bytesReceived = recv(clientSocket, (char*)&fileNameSize, sizeof(fileNameSize), 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file name size!" << std::endl;
                    return;
                }

                // Nhận tên file
                char* fileNameBuffer = new char[fileNameSize + 1]; // +1 để thêm ký tự kết thúc chuỗi '\0'
                bytesReceived = recv(clientSocket, fileNameBuffer, fileNameSize, 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file name!" << std::endl;
                    delete[] fileNameBuffer;
                    return;
                }

                fileNameBuffer[fileNameSize] = '\0'; // Đảm bảo kết thúc chuỗi hợp lệ
                std::string fileName(fileNameBuffer);

                std::cout << "Received file name: " << fileName << std::endl;

                // Nhận kích thước file
                int fileSize;
                bytesReceived = recv(clientSocket, (char*)&fileSize, sizeof(fileSize), 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file size!" << std::endl;
                    delete[] fileNameBuffer;
                    return;
                }

                // Nhận dữ liệu file
                char* fileBuffer = new char[fileSize];
                bytesReceived = recv(clientSocket, fileBuffer, fileSize, 0);
                if (bytesReceived == SOCKET_ERROR) {
                    std::cerr << "Error receiving file data!" << std::endl;
                    delete[] fileNameBuffer;
                    delete[] fileBuffer;
                    return;
                }
                std::vector<char> fileData(fileBuffer, fileBuffer + fileSize);


                sendMailWithAttachment2(accessToken, recipient, subject, "Email with list installed app sent successfully!", fileData, "installed_apps.txt");
                delete[] fileNameBuffer;
                delete[] fileBuffer;
            }

            // TERMINATE APP/PROCESS
            else if (mailJson.contains("body") && std::regex_match(std::string(mailJson["body"]), std::regex(R"(terminate app/process-\d+)"))) {
                std::string body = mailJson["body"];
                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);
                char response[1024] = { 0 };

                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string bodyres = response;
                sendEmail(accessToken, recipient, subject, bodyres);
            }

            // OPEN APP BY PATH
            else if (mailJson.contains("body") && std::regex_match(mailJson["body"].get<std::string>(), std::regex(R"(open app by path-(.*))"))) {
                std::string body = mailJson["body"];
                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);

                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string body2 = response;
                sendEmail(accessToken, recipient, subject, body2);
            }

            // OPEN APP BY NAME
            else if (mailJson.contains("body") && std::regex_match(mailJson["body"].get<std::string>(), std::regex(R"(open app by name-(\w+))"))) {
                std::string body = mailJson["body"];
                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);
                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string res = response;
                sendEmail(accessToken, recipient, subject, res);
            }

            // DISCONNECT
            else if (mailJson.contains("body") && mailJson["body"] == "disconnect") {
                std::string body = mailJson["body"];
                std::cout << "Command received: " << body << std::endl;

                // Gửi lại lệnh cho server
                send(clientSocket, body.c_str(), body.size(), 0);

                // Nhận kết quả từ server
                char response[1024] = { 0 };
                recv(clientSocket, response, sizeof(response) - 1, 0);
                std::cout << response << std::endl;
                std::string res = response;
                sendEmail(accessToken, recipient, subject, res);
                flag = false;
            }
        }
    }
}

#if 1
// Hàm vòng lặp kiểm tra mail
void checkMailLoop2(const std::string& accessToken, int clientSocket) {
    bool flag = true;
    while (true) {
        try {
            std::cout << "Checking email..." << std::endl;  // Thêm dòng này để theo dõi
            // Lấy dữ liệu mail mới nhất
            nlohmann::json mailJson = getLatestEmailData2(accessToken);

            // Xử lý mail
            std::cout << "Mail JSON: " << mailJson.dump(4) << std::endl;  // Thêm dòng này để kiểm tra dữ liệu

            processMail(mailJson, accessToken, clientSocket, flag);
            if (flag == false)
                break;
        }
        catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << std::endl;
        }

        std::cout << "Waiting for 10 seconds..." << std::endl;  // Để kiểm tra thời gian chờ
        // Tạm dừng 10 giây
        std::this_thread::sleep_for(std::chrono::seconds(10));
    }
}

#endif

//=================FINAL DECODE ============================

namespace {
    struct BIOFreeAll { void operator()(BIO* p) { BIO_free_all(p); } };
}

std::string Base64Encode(const std::vector<unsigned char>& binary)
{
    std::unique_ptr<BIO, BIOFreeAll> b64(BIO_new(BIO_f_base64()));
    BIO_set_flags(b64.get(), BIO_FLAGS_BASE64_NO_NL);
    BIO* sink = BIO_new(BIO_s_mem());
    BIO_push(b64.get(), sink);
    BIO_write(b64.get(), binary.data(), binary.size());
    BIO_flush(b64.get());
    const char* encoded;
    const long len = BIO_get_mem_data(sink, &encoded);
    return std::string(encoded, len);
}

// Hàm chuyển đổi Base64 URL-safe thành Base64 chuẩn
std::string convertToStandardBase64(const std::string& base64_url_safe) {
    std::string result = base64_url_safe;
    std::replace(result.begin(), result.end(), '-', '+');
    std::replace(result.begin(), result.end(), '_', '/');

    while (result.size() % 4 != 0) {
        result += '=';
    }
    return result;
}

// Chuyển đổi dữ liệu giải mã thành UTF-8 để đọc tiếng Việt
std::string convertToUTF8(const std::vector<unsigned char>& decoded_data) {
    std::string utf8_str(decoded_data.begin(), decoded_data.end());
    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
    try {
        return converter.to_bytes(converter.from_bytes(utf8_str));
    }
    catch (const std::range_error&) {
        return utf8_str;  // Trả về nếu không chuyển đổi được
    }
}

// Assumes no newlines or extra characters in encoded string
std::vector<unsigned char> Base64Decode(const char* encoded)
{
    std::unique_ptr<BIO, BIOFreeAll> b64(BIO_new(BIO_f_base64()));
    BIO_set_flags(b64.get(), BIO_FLAGS_BASE64_NO_NL);
    BIO* source = BIO_new_mem_buf(encoded, -1); // read-only source
    BIO_push(b64.get(), source);
    const int maxlen = strlen(encoded) / 4 * 3 + 1;
    std::vector<unsigned char> decoded(maxlen);
    const int len = BIO_read(b64.get(), decoded.data(), maxlen);
    decoded.resize(len);
    return decoded;
}

void printDecodedEmailBody(const std::string& base64_data) {
    std::string standard_base64 = convertToStandardBase64(base64_data);

    std::vector<unsigned char> decoded_data = Base64Decode(standard_base64.c_str());
    std::string decoded_message = convertToUTF8(decoded_data);

    std::cout << "Decoded email body: " << decoded_message << std::endl;
}

// Hàm giải mã HTML entities cơ bản
std::string decodeHtmlEntities(const std::string& input) {
    std::string output = input;
    output = std::regex_replace(output, std::regex("&quot;"), "\"");
    output = std::regex_replace(output, std::regex("&amp;"), "&");
    output = std::regex_replace(output, std::regex("&lt;"), "<");
    output = std::regex_replace(output, std::regex("&gt;"), ">");
    return output;
}

// Hàm xử lý UTF-8 (giữ nguyên kiểu string)
std::string decodeAndKeepUtf8(const std::string& input) {
    std::string decodedHtml = decodeHtmlEntities(input); // Giải mã HTML entities
    return decodedHtml; // Giữ nguyên kết quả ở dạng string
}