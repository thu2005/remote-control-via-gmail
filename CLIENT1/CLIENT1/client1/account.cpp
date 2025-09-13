#include "all.h"

// Hàm tạo danh sách Gmail và mật khẩu ban đầu
std::vector<std::pair<std::string, std::string>> createInitialAccounts() {
    std::vector<std::pair<std::string, std::string>> accounts;

    // Thêm 4 tài khoản Gmail ban đầu vào vector
    accounts.push_back({ "nguyenbachkhavan2005@gmail.com", "280205" });
    accounts.push_back({ "thunguyendoanxuan0405@gmail.com", "040505" });
    accounts.push_back({ "trantrucngoc@gmail.com", "220505" });
    accounts.push_back({ "yaobukuni459@gmail.com", "270205" });

    return accounts;
}

// Hàm ghi các tài khoản vào tệp
void writeAccountsToFile(const std::vector<std::pair<std::string, std::string>>& accounts, const std::string& filename) {
    std::ofstream outFile(filename, std::ios::out);  // Mở tệp để ghi
    if (!outFile) {
        std::cerr << "Failed to open file for writing!" << std::endl;
        return;
    }

    // Ghi tiêu đề
    outFile << "List of Gmail Accounts and Passwords\n";
    outFile << "====================================\n";

    // Ghi các tài khoản vào tệp
    for (const auto& account : accounts) {
        outFile << "Email: " << account.first << ", Password: " << account.second << std::endl;
    }

    // Đóng tệp sau khi ghi
    outFile.close();
    std::cout << "Accounts have been written to " << filename << std::endl;
}

// Hàm cho phép người dùng nhập tài khoản Gmail và mật khẩu mới
void addAccountFromUser(std::vector<std::pair<std::string, std::string>>& accounts, std::string email, std::string password) {

    accounts.push_back({ email, password });

    std::cout << "Account added successfully!" << std::endl;
}

// Hàm in danh sách tài khoản
void printAccounts(const std::vector<std::pair<std::string, std::string>>& accounts) {
    for (const auto& account : accounts) {
        std::cout << "Email: " << account.first << ", Password: " << account.second << std::endl;
    }
}


std::vector<std::pair<std::string, std::string>> readAccountsFromFile(const std::string& filename) {
    std::vector<std::pair<std::string, std::string>> accounts;
    std::ifstream inFile(filename);

    if (!inFile) {
        std::cerr << "Failed to open file for reading!" << std::endl;
        return accounts;
    }

    std::string line;
    // Đọc từng dòng trong tệp
    while (std::getline(inFile, line)) {
        // Tìm vị trí của "Email: "
        size_t emailPos = line.find("Email: ");
        if (emailPos != std::string::npos) {
            // Cắt chuỗi email và mật khẩu
            std::string email = line.substr(emailPos + 7); // Email bắt đầu sau "Email: "
            size_t passwordPos = email.find("Password: ");
            if (passwordPos != std::string::npos) {
                std::string password = email.substr(passwordPos + 10); // Mật khẩu bắt đầu sau "Password: "
                email = email.substr(0, passwordPos - 2); // Cắt email từ vị trí đầu đến "Password"
                accounts.push_back({ email, password });
            }
        }
    }

    inFile.close();
    return accounts;
}


// Hàm kiểm tra xem email có tồn tại trong danh sách không
bool isEmailPasswordInList(const std::vector<std::pair<std::string, std::string>>& accounts, const std::string& emailToCheck, const std::string& passwordToCheck) {
    for (const auto& account : accounts) {
        if (account.first == emailToCheck && account.second == passwordToCheck) {
            return true; // Email và mật khẩu đều đúng
        }
    }
    return false; // Không tìm thấy email và mật khẩu khớp
}


bool isEmailInList(const std::vector<std::pair<std::string, std::string>>& accounts, const std::string& emailToCheck) {
    /*if (emailToCheck == "nguyenbachkhavan@gmail.com")
        return true;*/
    for (const auto& account : accounts) {
        if (account.first == emailToCheck) {
            return true; // Email  đều đúng
        }
    }
    return false; // Không tìm thấy email và
}


void processUsers(std::vector<std::pair<std::string, std::string>>& accounts, int clientSocket, std::string recipient, std::string& password, int& check, const std::string accessToken, const std::string subject) {


    if (accounts.size() == 0) {
        std::vector<std::pair<std::string, std::string>> gmailAccounts = createInitialAccounts();
        accounts = gmailAccounts;
    }


    if (subject == "[MMT-response]" || recipient == "hostsocket4@gmail.com") {
        //neu mail den tu host thi khong doc
        check = 0;
        return;
    }

    if (isEmailPasswordInList(accounts, recipient, password)) {
        //std::cout << "The email " << emailToCheck << " is already in the list." << std::endl;
        check = 1;
        /*std::cout << "thanh cong";*/
        return;
    }
    else {
        std::string subjectx = "[MMT-response]";
        if (!isEmailInList(accounts, recipient)) {
            char response[1024] = "Your email is not in the admins list.\nIf you want  to be added to the list, please answer the question below :\n 'The first date of the group meeting of computer network project?'";
            //gui mail hoi nguoi dung
            std::string body = response;
            sendEmail(accessToken, recipient, subjectx, body);

            //nhan mail tu nguoi dung
            while (true) {
                try {
                    std::cout << "Checking email to receive answer..." << std::endl;  // Thêm dòng này để theo dõi
                    // Lấy dữ liệu mail mới nhất
                    nlohmann::json mailJson = getLatestEmailData2(accessToken);

                    // Xử lý mail
                    std::cout << "Mail JSON: " << mailJson.dump(4) << std::endl;  // Thêm dòng này để kiểm tra dữ liệu

                    /* processMail(mailJson, accessToken, clientSocket);*/
                    std::string subject2;
                    if (mailJson.contains("subject") && mailJson["subject"].is_string()) {
                        subject2 = mailJson["subject"];
                    }

                    if (mailJson.contains("subject") && subject2.substr(0, 20) == "[MMT-request]-000000" && subject2.length() == 20) {




                        if (mailJson.contains("body") && mailJson["body"] == "27/10/2024") {


                            std::string body2 = "Correct answer!! Please enter password ( 6- digit only)  ";
                            sendEmail(accessToken, recipient, subjectx, body2);

                            while (true) {
                                try {
                                    std::cout << "Checking email to receive password..." << std::endl;

                                    nlohmann::json mailJsonx = getLatestEmailData2(accessToken);

                                    // Log the JSON data to understand the structure
                                    std::cout << "Mail JSON: " << mailJsonx.dump(4) << std::endl;
                                    std::string subject4;
                                    if (mailJson.contains("subject") && mailJson["subject"].is_string()) {
                                        subject4 = mailJson["subject"];
                                    }
                                    // Check if "body" is a string
                                    if (mailJson.contains("subject") && subject2.substr(0, 20) == "[MMT-request]-000000" && subject2.length() == 20) {
                                        if (mailJsonx.contains("body") && mailJsonx["body"].is_string()) {
                                            std::string body = mailJsonx["body"];
                                            std::cout << "Body Content: '" << body << "'" << std::endl;  // Log body to inspect

                                            // Check if the body has exactly 6 characters
                                            if (body.size() == 6) {
                                                password = body;
                                                std::cout << "Password received: " << password << std::endl;

                                                // Send the response with the password
                                                std::string response3 = "Your password is: " + password + "\n\n" + "Your email has been added to the list.";
                                                addAccountFromUser(accounts, recipient, password);
                                                writeAccountsToFile(accounts, "accounts.txt");
                                                sendEmail(accessToken, recipient, subjectx, response3);

                                                break; // Exit the loop after successfully processing the password
                                            }
                                            else if (mailJsonx.contains("body") && mailJsonx["body"] == "No Answer") {

                                                //da nhan duoc mail tra loi cau hoi

                                                check = 0;

                                                std::string nopass = "You have not completed the password update yet, you will not be added to the admin list!";
                                                sendEmail(accessToken, recipient, subjectx, nopass);
                                                return;
                                            }
                                        }

                                    }
                                }
                                catch (const std::exception& e) {
                                    std::cerr << "Error: " << e.what() << std::endl;
                                }

                                std::cout << "Waiting for 10 seconds..." << std::endl;
                                std::this_thread::sleep_for(std::chrono::seconds(10));
                            }
                            check = 1;

                            break;
                        }
                        else if (mailJson.contains("body") && mailJson["body"] == "No Answer") {
                            check = 0;
                            //da nhan duoc mail tra loi cau hoi
                            std::string noanswer = "You don't have correct answer, you will not be added to the admin list!";
                            sendEmail(accessToken, recipient, subjectx, noanswer);
                            return;
                            //break;
                        }
                    }
                    //check = 0;
                }

                catch (const std::exception& e) {
                    std::cerr << "Error: " << e.what() << std::endl;
                }

                std::cout << "Waiting for 10 seconds..." << std::endl;  // Để kiểm tra thời gian chờ
                // Tạm dừng 10 giây
                std::this_thread::sleep_for(std::chrono::seconds(10));
            }


        }
        else {
            char response[1024] = "Password is incorrect!";
            //gui mail hoi nguoi dung
            std::string body = response;
            sendEmail(accessToken, recipient, subjectx, body);
            check = 0;
        }
    }



}
