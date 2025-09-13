#pragma once

#ifndef MAIL_H
#define MAIL_H

#include <curl/curl.h>
#include <json/json.h>
#include <string>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <nlohmann/json.hpp>
#include <sstream>
#include <fstream>
#include <openssl/buffer.h>

#include <openssl/ssl.h>
#include <openssl/err.h>

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include <locale>
#include <codecvt>
#include <regex>
#include <opencv2/opencv.hpp>
#include <thread>
#include <chrono>
#include <unordered_map>
#include <filesystem>

using json = nlohmann::json;


size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp);
std::string getAccessToken(const std::string& code, const std::string& clientId, const std::string& clientSecret, const std::string& redirectUri);
std::string getAccessTokenFromRefreshToken(const std::string& client_id, const std::string& client_secret, const std::string& refresh_token);
bool isAccessTokenValid(const std::string& access_token);


//=================
std::string getEmailDetailss(const std::string& emailId, const std::string& access_token);
void printLatestEmailData(const std::string& access_token);
std::string cleanEmailBody(const std::string& body);
std::string extractEmailAddress(const std::string& fromHeader);
nlohmann::json getLatestEmailData2(const std::string& accessToken);
void processMail(const nlohmann::json& mailJson, const std::string& accessToken, int clientSocket, bool& flag);
void checkMailLoop2(const std::string& accessToken, int clientSocket);

//====== DECODE =====
std::string Base64Encode(const std::vector<unsigned char>& binary);
std::string convertToStandardBase64(const std::string& base64_url_safe);
std::string convertToUTF8(const std::vector<unsigned char>& decoded_data);
std::vector<unsigned char> Base64Decode(const char* encoded);
void printDecodedEmailBody(const std::string& base64_data);
std::string decodeHtmlEntities(const std::string& input);
std::string decodeAndKeepUtf8(const std::string& input);


//=============== SEND MAIL ==================
void fetchEmails(const std::string& accessToken);
std::string base64Encode(const std::string& input);
void sendEmail(const std::string& accessToken, const std::string& to, const std::string& subject, const std::string& body);
void sendMailWithAttachment(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::vector<char>& imageData);
void sendMailWithAttachmentTxt(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::vector<char>& fileData);
void sendMailWithAttachmentVideo(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::vector<char>& videoData);
void sendMailWithAttachment3(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::string& fileName, const std::vector<char>& fileBuffer);
void sendMailWithAttachment2(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body,
    const std::vector<char>& fileData, const std::string& filename);
std::string Base64Encode2(const std::vector<unsigned char>& binary);
std::vector<unsigned char> ReadFileToBuffer(const std::string& filePath);
void sendMailWithEmbeddedImage2(const std::string& accessToken, const std::string& to,
    const std::string& subject, const std::string& body, const std::string& imagePath);

//=============== ACCOUNT ======================
void processUsers(std::vector<std::pair<std::string, std::string>>& accounts, int clientSocket, std::string recipient, std::string& password, int& check, const std::string accessToken, const std::string subject);
bool isEmailInList(const std::vector<std::pair<std::string, std::string>>& accounts, const std::string& emailToCheck);
bool isEmailPasswordInList(const std::vector<std::pair<std::string, std::string>>& accounts, const std::string& emailToCheck, const std::string& passwordToCheck);
std::vector<std::pair<std::string, std::string>> readAccountsFromFile(const std::string& filename);
void printAccounts(const std::vector<std::pair<std::string, std::string>>& accounts);
void addAccountFromUser(std::vector<std::pair<std::string, std::string>>& accounts, std::string email, std::string password);
void writeAccountsToFile(const std::vector<std::pair<std::string, std::string>>& accounts, const std::string& filename);

std::vector<std::pair<std::string, std::string>> createInitialAccounts();

#endif