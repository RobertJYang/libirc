// Copyright (c) 2025 Huawei Technologies Co., Ltd.
// openUBMC is licensed under Mulan PSL v2.
// You can use this software according to the terms and conditions of the Mulan PSL v2.
// You may obtain a copy of Mulan PSL v2 at:
//         http://license.coscl.org.cn/MulanPSL2
// THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
// EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
// MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
// See the Mulan PSL v2 for more details.
//
// Description: KVM独立客户端接口定义

#ifndef KVM_CLIENT_HPP
#define KVM_CLIENT_HPP

#include <string>
#include "websocket_client.hpp"
#include "authentication_manager.hpp"

class KvmClient : public WebSocketClient {
public:
    KvmClient();
    ~KvmClient() override;

    void SetErrorHandler(std::function<void(const std::exception&)> handler);
    void SetCloseHandler(std::function<void(const uint16_t&)> handler);
    void SetLogHandler(std::function<void(const std::string&)> handler);

    int OpenKvm(const char* host, const char* port,
        const char* userName, const char* password, const char* kvmMode);
    int CloseKvm();

protected:
    void OnMessage(const std::string& message) override;
    void OnClose(const websocket::close_reason& cr) override;
    void OnError(const std::exception& error) override;

private:
    std::function<void(const std::exception&)> errorHandler_;               // 错误处理回调函数
    std::function<void(const websocket::close_reason&)> closeHandler_;      // 会话关闭处理回调函数
    std::function<void(const std::string&)> logHandler_;                    // 日志处理回调函数
    void ProcessConnectRsp(const std::vector<uint8_t>& body);
    void ProcessImageData(const std::vector<uint8_t>& body);
    void LogMessage(const std::string& message);

    std::unique_ptr<AuthenticationManager> authManager_;
    bool isConnected_{false};  // 是否连接到KVM
};

#endif  // KVM_CLIENT_HPP