#include "all.h"


// Function to fetch emails using Gmail API with libcurl
void fetchEmails(const std::string& accessToken) {
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    curl = curl_easy_init();
    if (curl) {
        std::string url = "https://gmail.googleapis.com/gmail/v1/users/me/messages";

        // Set the URL and configure headers for OAuth2
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());

        // Set the Authorization header with the Bearer token
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + accessToken).c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

        // Set the write callback function to store the response data
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

        // Perform the request
        res = curl_easy_perform(curl);

        // Check for errors
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }
        else {
            // Parse the JSON response
            try {
                json jsonResponse = json::parse(readBuffer);
                for (const auto& email : jsonResponse["messages"]) {
                    std::cout << "Email ID: " << email["id"] << std::endl;
                }
            }
            catch (const json::exception& e) {
                std::cerr << "Error parsing JSON: " << e.what() << std::endl;
            }
        }

        // Clean up
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
}

std::string base64Encode(const std::string& input) {
    static const char encode_table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string encoded;
    int val = 0, valb = -6;
    for (char c : input) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            encoded.push_back(encode_table[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) encoded.push_back(encode_table[((val << 8) >> (valb + 8)) & 0x3F]);
    while (encoded.size() % 4) encoded.push_back('=');
    return encoded;
}

void sendEmail(const std::string& accessToken, const std::string& to, const std::string& subject, const std::string& body) {
    // Create the email content in MIME format
    std::stringstream email;
    email << "To: " << to << "\r\n";
    email << "Subject: " << subject << "\r\n";
    email << "\r\n";  // Separate headers and body
    email << body;

    // Encode the email in Base64 URL encoding (required by Gmail API)
    std::string encodedEmail = base64Encode(email.str());

    // Create the JSON request payload
    json jsonPayload = {
        {"raw", encodedEmail}
    };

    // Convert JSON payload to string
    std::string jsonString = jsonPayload.dump();

    // Set up the CURL request
    CURL* curl = curl_easy_init();
    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + accessToken).c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");

        curl_easy_setopt(curl, CURLOPT_URL, "https://gmail.googleapis.com/gmail/v1/users/me/messages/send");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonString.c_str());

        // Perform the request
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }
        else {
            std::cout << "Email sent successfully!" << std::endl;
        }

        // Clean up
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
}


// Hàm chuyển std::vector<char> sang std::vector<unsigned char>
std::vector<unsigned char> convertToUnsignedCharVector(const std::vector<char>& input) {
    return std::vector<unsigned char>(input.begin(), input.end());
}



void sendMailWithAttachment(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::vector<char>& imageData) {

    // Chuyển dữ liệu ảnh từ std::vector<char> sang std::vector<unsigned char>
    std::vector<unsigned char> imageVec = convertToUnsignedCharVector(imageData);
    // Mã hóa dữ liệu ảnh thành base64
    std::string base64Encoded = Base64Encode(imageVec);

    // Tiến hành xây dựng email với đính kèm    
    std::stringstream email;
    email << "To: " << to << "\r\n";
    email << "Subject: " << subject << "\r\n";
    email << "Content-Type: multipart/mixed; boundary=\"boundary123\"\r\n\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: text/plain\r\n\r\n";
    email << body << "\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: application/octet-stream; name=\"screenshot.png\"\r\n";
    email << "Content-Transfer-Encoding: base64\r\n";
    email << "Content-Disposition: attachment; filename=\"screenshot.png\"\r\n\r\n";
    email << base64Encoded << "\r\n";
    email << "--boundary123--";

    // Mã hóa email thành base64 để gửi qua API Gmail
    std::string emailStr = email.str();  // Lấy chuỗi email từ stringstream
    std::vector<unsigned char> emailVec(emailStr.begin(), emailStr.end());  // Chuyển thành std::vector<unsigned char>
    std::string encodedEmail = Base64Encode(emailVec);  // Gọi hàm Base64Encode

    // Tiến hành gửi email qua Gmail API
    CURL* curl = curl_easy_init();
    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + accessToken).c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");

        json jsonPayload = { {"raw", encodedEmail} };
        std::string jsonString = jsonPayload.dump();

        curl_easy_setopt(curl, CURLOPT_URL, "https://gmail.googleapis.com/gmail/v1/users/me/messages/send");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonString.c_str());

        // Thực hiện yêu cầu gửi email
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }
        else {
            std::cout << "Email sent successfully!" << std::endl;
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
}


void sendMailWithAttachmentTxt(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::vector<char>& fileData) {

    // Chuyển dữ liệu nhận được thành chuỗi để xử lý
    std::string dataStr(fileData.begin(), fileData.end());

    // Chuẩn bị một stringstream để ghi dữ liệu vào
    std::stringstream fileContent;
    std::istringstream iss(dataStr);
    std::string word;

    // Duyệt qua các từ trong dữ liệu và thêm mỗi từ vào một dòng mới
    while (iss >> word) {
        fileContent << word << '\n';  // Mỗi từ sẽ xuống dòng mới
    }

    // Chuyển dữ liệu từ stringstream thành std::vector<unsigned char>
    std::string fileString = fileContent.str();
    std::vector<unsigned char> fileVec(fileString.begin(), fileString.end());

    // Mã hóa dữ liệu file thành base64
    std::string base64Encoded = Base64Encode(fileVec);

    // Tiến hành xây dựng email với đính kèm    
    std::stringstream email;
    email << "To: " << to << "\r\n";
    email << "Subject: " << subject << "\r\n";
    email << "Content-Type: multipart/mixed; boundary=\"boundary123\"\r\n\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: text/plain\r\n\r\n";
    email << body << "\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: text/plain; name=\"keylogger.txt\"\r\n";
    email << "Content-Transfer-Encoding: base64\r\n";
    email << "Content-Disposition: attachment; filename=\"keylogger.txt\"\r\n\r\n";
    email << base64Encoded << "\r\n";
    email << "--boundary123--";

    // Mã hóa email thành base64 để gửi qua API Gmail
    std::string emailStr = email.str();  // Lấy chuỗi email từ stringstream
    std::vector<unsigned char> emailVec(emailStr.begin(), emailStr.end());  // Chuyển thành std::vector<unsigned char>
    std::string encodedEmail = Base64Encode(emailVec);  // Gọi hàm Base64Encode

    // Tiến hành gửi email qua Gmail API
    CURL* curl = curl_easy_init();
    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + accessToken).c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");

        json jsonPayload = { {"raw", encodedEmail} };
        std::string jsonString = jsonPayload.dump();

        curl_easy_setopt(curl, CURLOPT_URL, "https://gmail.googleapis.com/gmail/v1/users/me/messages/send");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonString.c_str());

        // Thực hiện yêu cầu gửi email
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }
        else {
            std::cout << "Email sent successfully!" << std::endl;
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
}


void sendMailWithAttachmentVideo(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::vector<char>& videoData) {

    // Chuyển dữ liệu video từ std::vector<char> sang std::vector<unsigned char>
    std::vector<unsigned char> videoVec = convertToUnsignedCharVector(videoData);

    // Mã hóa dữ liệu video thành base64
    std::string base64Encoded = Base64Encode(videoVec);

    // Tiến hành xây dựng email với đính kèm video
    std::stringstream email;
    email << "To: " << to << "\r\n";
    email << "Subject: " << subject << "\r\n";
    email << "Content-Type: multipart/mixed; boundary=\"boundary123\"\r\n\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: text/plain\r\n\r\n";
    email << body << "\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: video/mp4; name=\"webcam.mp4\"\r\n";  // Loại MIME cho video
    email << "Content-Transfer-Encoding: base64\r\n";
    email << "Content-Disposition: attachment; filename=\"webcam.mp4\"\r\n\r\n";
    email << base64Encoded << "\r\n";
    email << "--boundary123--";

    // Mã hóa email thành base64 để gửi qua API Gmail
    std::string emailStr = email.str();  // Lấy chuỗi email từ stringstream
    std::vector<unsigned char> emailVec(emailStr.begin(), emailStr.end());  // Chuyển thành std::vector<unsigned char>
    std::string encodedEmail = Base64Encode(emailVec);  // Gọi hàm Base64Encode

    // Tiến hành gửi email qua Gmail API
    CURL* curl = curl_easy_init();
    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + accessToken).c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");

        json jsonPayload = { {"raw", encodedEmail} };
        std::string jsonString = jsonPayload.dump();

        curl_easy_setopt(curl, CURLOPT_URL, "https://gmail.googleapis.com/gmail/v1/users/me/messages/send");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonString.c_str());

        // Thực hiện yêu cầu gửi email
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }
        else {
            std::cout << "Email sent successfully!" << std::endl;
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
}


std::string getMimeTypeFromExtension(const std::string& filePath) {
    std::unordered_map<std::string, std::string> mimeTypes = {
        {"mp4", "video/mp4"},
        {"jpg", "image/jpeg"},
        {"jpeg", "image/jpeg"},
        {"png", "image/png"},
        {"pdf", "application/pdf"},
        {"ppt", "application/vnd.ms-powerpoint"},
        {"pptx", "application/vnd.openxmlformats-officedocument.presentationml.presentation"},
        {"xls", "application/vnd.ms-excel"},
        {"xlsx", "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"},
        {"txt", "text/plain"},
        {"cpp", "text/x-c++src"},
        {"html", "text/html"},
        // Thêm các phần mở rộng khác nếu cần
    };

    std::string extension = filePath.substr(filePath.find_last_of(".") + 1);
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

    auto it = mimeTypes.find(extension);
    if (it != mimeTypes.end()) {
        return it->second;
    }
    else {
        return "application/octet-stream";  // Mặc định nếu không xác định được
    }
}


void sendMailWithAttachment3(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::string& fileName, const std::vector<char>& fileBuffer) {
    // Mã hóa dữ liệu file thành base64
    std::vector<unsigned char> fileVec(fileBuffer.begin(), fileBuffer.end());
    std::string base64Encoded = Base64Encode(fileVec);

    // Lấy MIME type từ phần mở rộng của file
    std::string mimeType = getMimeTypeFromExtension(fileName);

    // Tiến hành xây dựng email với đính kèm file
    std::stringstream email;
    email << "To: " << to << "\r\n";
    email << "Subject: " << subject << "\r\n";
    email << "Content-Type: multipart/mixed; boundary=\"boundary123\"\r\n\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: text/plain\r\n\r\n";
    email << body << "\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: " << mimeType << "; name=\"" << fileName << "\"\r\n";
    email << "Content-Transfer-Encoding: base64\r\n";
    email << "Content-Disposition: attachment; filename=\"" << fileName << "\"\r\n\r\n";
    email << base64Encoded << "\r\n";
    email << "--boundary123--";

    // Mã hóa email thành base64 để gửi qua API Gmail
    std::string emailStr = email.str();  // Lấy chuỗi email từ stringstream
    std::vector<unsigned char> emailVec(emailStr.begin(), emailStr.end());  // Chuyển thành std::vector<unsigned char>
    std::string encodedEmail = Base64Encode(emailVec);  // Gọi hàm Base64Encode

    // Tiến hành gửi email qua Gmail API
    CURL* curl = curl_easy_init();
    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + accessToken).c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");

        json jsonPayload = { {"raw", encodedEmail} };
        std::string jsonString = jsonPayload.dump();

        curl_easy_setopt(curl, CURLOPT_URL, "https://gmail.googleapis.com/gmail/v1/users/me/messages/send");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonString.c_str());

        // Thực hiện yêu cầu gửi email
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }
        else {
            std::cout << "Email sent successfully!" << std::endl;
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
}


void sendMailWithAttachment2(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::vector<char>& fileData, const std::string& filename) {

    // Chuyển dữ liệu nhận được thành chuỗi để xử lý
    std::string dataStr(fileData.begin(), fileData.end());

    // Chuẩn bị một stringstream để ghi dữ liệu vào
    std::stringstream fileContent;

    // Duyệt qua các ký tự trong chuỗi dataStr
    for (char c : dataStr) {
        // Nếu ký tự là dấu xuống dòng (\n), thêm một dấu xuống dòng vào fileContent
        if (c == '\n') {
            fileContent << '\n';  // Thêm dấu xuống dòng vào
        }
        else {
            fileContent << c;  // Thêm ký tự hiện tại vào chuỗi
        }
    }

    // Chuyển dữ liệu từ stringstream thành std::vector<unsigned char>
    std::string fileString = fileContent.str();
    std::vector<unsigned char> fileVec(fileString.begin(), fileString.end());

    // Mã hóa dữ liệu file thành base64
    std::string base64Encoded = Base64Encode(fileVec);

    // Tiến hành xây dựng email với đính kèm    
    std::stringstream email;
    email << "To: " << to << "\r\n";
    email << "Subject: " << subject << "\r\n";
    email << "Content-Type: multipart/mixed; boundary=\"boundary123\"\r\n\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: text/plain\r\n\r\n";
    email << body << "\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: text/plain; name=\"" << filename << "\"\r\n";
    email << "Content-Transfer-Encoding: base64\r\n";
    email << "Content-Disposition: attachment; filename=\"" << filename << "\"\r\n\r\n";
    email << base64Encoded << "\r\n";
    email << "--boundary123--";

    // Mã hóa email thành base64 để gửi qua API Gmail
    std::string emailStr = email.str();  // Lấy chuỗi email từ stringstream
    std::vector<unsigned char> emailVec(emailStr.begin(), emailStr.end());  // Chuyển thành std::vector<unsigned char>
    std::string encodedEmail = Base64Encode(emailVec);  // Gọi hàm Base64Encode

    // Tiến hành gửi email qua Gmail API
    CURL* curl = curl_easy_init();
    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + accessToken).c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");

        json jsonPayload = { {"raw", encodedEmail} };
        std::string jsonString = jsonPayload.dump();

        curl_easy_setopt(curl, CURLOPT_URL, "https://gmail.googleapis.com/gmail/v1/users/me/messages/send");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonString.c_str());

        // Thực hiện yêu cầu gửi email
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }
        else {
            std::cout << "Email sent successfully!" << std::endl;
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
}


// send mail dạng html
std::string Base64Encode2(const std::vector<unsigned char>& binary)
{
    // Tạo bộ nhớ BIO
    std::unique_ptr<BIO, decltype(&BIO_free_all)> b64(BIO_new(BIO_f_base64()), BIO_free_all);
    BIO_set_flags(b64.get(), BIO_FLAGS_BASE64_NO_NL);  // Không thêm newline vào chuỗi base64
    BIO* sink = BIO_new(BIO_s_mem());  // Bộ đệm lưu trữ dữ liệu base64
    BIO_push(b64.get(), sink);  // Chuyển dữ liệu qua b64 và sink

    // Viết dữ liệu vào BIO
    BIO_write(b64.get(), binary.data(), binary.size());
    BIO_flush(b64.get());  // Đảm bảo rằng tất cả dữ liệu đã được xử lý

    // Lấy kết quả base64 từ BIO
    const char* encoded;
    const long len = BIO_get_mem_data(sink, &encoded);
    return std::string(encoded, len);  // Trả về chuỗi base64
}

// Hàm đọc nội dung file vào buffer
std::vector<unsigned char> ReadFileToBuffer(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);
    std::vector<unsigned char> buffer;

    if (file) {
        file.seekg(0, std::ios::end);
        size_t size = file.tellg();
        file.seekg(0, std::ios::beg);
        buffer.resize(size);
        file.read(reinterpret_cast<char*>(buffer.data()), size);
    }
    return buffer;
}

// Hàm gửi email với ảnh nhúng
void sendMailWithEmbeddedImage2(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body, const std::string& imagePath)
{
    // Đọc ảnh vào bộ đệm
    std::vector<unsigned char> imageBuffer = ReadFileToBuffer(imagePath);

    // Mã hóa ảnh thành base64
    std::string base64EncodedImage = Base64Encode2(imageBuffer);

    // Xây dựng email dạng HTML với ảnh nhúng
    std::stringstream email;
    email << "To: " << to << "\r\n";
    email << "Subject: " << subject << "\r\n";
    email << "Content-Type: multipart/related; boundary=\"boundary123\"\r\n\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: text/html; charset=UTF-8\r\n\r\n";
    email << body << "<br><img src=\"cid:help.png\" alt=\"Embedded Image\" />\r\n";
    email << "--boundary123\r\n";
    email << "Content-Type: image/png; name=\"help.png\"\r\n";
    email << "Content-Transfer-Encoding: base64\r\n";
    email << "Content-ID: <help.png>\r\n";  // CID (Content-ID) để tham chiếu trong HTML
    email << "Content-Disposition: inline; filename=\"help.png\"\r\n\r\n";
    email << base64EncodedImage << "\r\n";
    email << "--boundary123--";

    // Mã hóa email thành base64 để gửi qua Gmail API
    std::string emailStr = email.str();  // Lấy chuỗi email từ stringstream
    std::vector<unsigned char> emailVec(emailStr.begin(), emailStr.end());  // Chuyển thành std::vector<unsigned char>
    std::string encodedEmail = Base64Encode2(emailVec);  // Gọi hàm Base64Encode

    // Tiến hành gửi email qua Gmail API
    CURL* curl = curl_easy_init();
    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + accessToken).c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");

        json jsonPayload = { {"raw", encodedEmail} };
        std::string jsonString = jsonPayload.dump();

        curl_easy_setopt(curl, CURLOPT_URL, "https://gmail.googleapis.com/gmail/v1/users/me/messages/send");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonString.c_str());

        // Thực hiện yêu cầu gửi email
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }
        else {
            std::cout << "Email sent successfully!" << std::endl;
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
}


