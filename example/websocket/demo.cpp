#include <iostream>
#include <string>
#include "kvm_client.hpp"
#include "image_process.hpp"

char host[256], port[256], username[256], password[256], kvmMode[256];

void printMenu() {
    std::cout << "=============================\n"
              << "KVM Client Test Menu:\n"
              << "1. Open KVM Connection\n"
              << "2. Close KVM Connection\n"
              << "3. Exit\n"
              << "=============================\n"
              << "Enter your choice: ";
}

void handleOpenKvm(KvmClient& kvmClient) {
    std::cout << "Enter host: "; std::cin >> host;
    std::cout << "Enter port: "; std::cin >> port;
    std::cout << "Enter username: "; std::cin >> username;
    std::cout << "Enter password: "; std::cin >> password;
    std::cout << "Enter KVM mode: "; std::cin >> kvmMode;

    int result = kvmClient.OpenKvm(host, port, username, password, kvmMode);
    if (result == EXIT_SUCCESS) {
        std::cout << "KVM connection opened successfully.\n";
    } else {
        std::cerr << "Failed to open KVM connection. errorCode: " << result << "\n";
    }

    std::fill_n(std::begin(password), sizeof(password), 0);
}

void handleCloseKvm(KvmClient& kvmClient, bool& isRunning) {
    int result = kvmClient.CloseKvm();
    if (result == 0) {
        std::cout << "KVM connection closed successfully.\n";
    } else {
        std::cerr << "Failed to close KVM connection. errorCode: " << result << "\n";
    }
    isRunning = false;
}

int main() {
    KvmClient kvmClient;
    kvmClient.SetLogHandler([](const std::string& message) { std::cout << message << std::endl; });
    kvmClient.SetErrorHandler([](const std::exception& e) { std::cerr << "Error: " << e.what() << std::endl; });
    kvmClient.SetCloseHandler([](const uint16_t& closeCode) {
        std::cout << "Connection closed. closeCode: " << closeCode << std::endl;
    });

    ImageProcess imageProcess(kvmClient);

    bool isRunning = true;
    while (isRunning) {
        printMenu();
        int choice;
        std::cin >> choice;
        switch (choice) {
        case 1: handleOpenKvm(kvmClient); break;
        case 2: handleCloseKvm(kvmClient, isRunning); break;
        case 3: isRunning = false; std::cout << "Exiting...\n"; break;
        default: std::cerr << "Invalid choice. Please try again.\n"; break;
        }
    }
    return 0;
}