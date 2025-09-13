#include <iostream>
#include <string>
#include <curl/curl.h>

// Định nghĩa hàm callback trước
size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t total_size = size * nmemb;
    ((std::string*)userp)->append((char*)contents, total_size);
    return total_size;
}

// Hàm để lấy access token
std::string get_access_token(const std::string& code, const std::string& client_id, const std::string& client_secret, const std::string& redirect_uri) {
    std::string token_url = "https://oauth2.googleapis.com/token";
    std::string post_fields = "code=" + code + "&"
        "client_id=" + client_id + "&"
        "client_secret=" + client_secret + "&"
        "redirect_uri=" + redirect_uri + "&"
        "grant_type=authorization_code";

    CURL* curl;
    CURLcode res;
    std::string response;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, token_url.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_fields.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        res = curl_easy_perform(curl);

        if (res != CURLE_OK) {
            std::cerr << "Error: " << curl_easy_strerror(res) << std::endl;
        }

        curl_easy_cleanup(curl);
    }

    curl_global_cleanup();
    return response;
}

void takeRefreshToken() {
    std::string code = "4/0AanRRrtknDFgZF9Dwph4yiLsujfZw9XolMViPaAsiukneWQ-6lQ9KVoC9lyds9Qd8XaT3w"; // Thay bằng mã uỷ quyền từ URL
    std::string client_id = "8246397283-mu8evrl07dic39nkv3nr4tqrsadvh9kr.apps.googleusercontent.com";
    std::string client_secret = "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";
    std::string redirect_uri = "http://localhost";

    std::string response = get_access_token(code, client_id, client_secret, redirect_uri);
    std::cout << "Phản hồi từ Google API:\n" << response << std::endl;


}
//int main() {
//    takeRefreshToken();
//    return 0;
//}