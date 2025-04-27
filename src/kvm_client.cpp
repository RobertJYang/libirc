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

#include <cstdlib>
#include <iostream>
#include <thread>
#include <memory>
#include <string>
#include "websocket_client.hpp"
#include "authentication_manager.hpp"
#include "kvm_client.hpp"

KvmClient::KvmClient() = default;

KvmClient::~KvmClient() {
    StopHeartbeat();
    Disconnect();
}

// 注册错误处理函数
void KvmClient::SetErrorHandler(std::function<void(const std::exception&)> handler) {
    errorHandler_ = std::move(handler);
}

// 注册会话关闭处理函数
void KvmClient::SetCloseHandler(std::function<void(const uint16_t&)> handler) {
    closeHandler_ = std::move(handler);
}

// 注册日志处理函数
void KvmClient::SetLogHandler(std::function<void(const std::string&)> handler) {
    logHandler_ = std::move(handler);
}

int KvmClient::OpenKvm(const char* host, const char* port,
    const char* userName, const char* password, const char* kvmMode) {
    
    if (isConnected_) {
        LogMessage("OpenKvm: Already connected to KVM.");
        return E_ALREADY_CONNECTED;
    }

    try {
        if (!authManager_) {
            authManager_ = std::make_unique<AuthenticationManager>();
        }

        auto create_res = authManager_->HttpCreateSession(host, port, userName, password, kvmMode);
        if (!create_res) {
            LogMessage("OpenKvm: Failed to create session.");
            return E_ERR;
        }
        auto info = authManager_->GetCreateSessionResultInfo();
        const HttpSuccInfo* pSuccType = boost::get<HttpSuccInfo>(&info);
        const HttpFailInfo* pFailType = boost::get<HttpFailInfo>(&info);
        if (!pSuccType) {
            if (!pFailType) {
                LogMessage("OpenKvm: Unknown create session result type.");
                return E_ERR;
            }

            auto it = ERROR_CODE_MAP.find(pFailType->errorCode);
            if (it != ERROR_CODE_MAP.end()) {
                return it->second; // 返回对应的错误码
            }

            // 如果错误码未在映射中定义，返回通用错误
            return E_ERR;
        }

        Connect(host, std::to_string(pSuccType->kvmPort), "/websocket/kvm");
        std::thread t([this]() { Run(); });
        std::this_thread::sleep_for(std::chrono::seconds(1));   // 稍微等待1秒保证I/O服务已启动
        
        PackData pack_data;
        Send(pack_data.ConnectKvm(pSuccType->token));
        StartHeartbeat(std::chrono::seconds(HEARTBEAT_INTERVAL));
        t.detach();
    }
    catch(const std::exception& e) {
        LogMessage(std::string("Exception in OpenKvm: ") + e.what());
        Disconnect();
        OnError(e);
        return E_ERR;
    }
    
    isConnected_ = true;
    LogMessage("Open KVM successfully.");
    return E_OK;
}

int KvmClient::CloseKvm() {
    if (!isConnected_) {
        LogMessage("Not connected to KVM.");
        return E_NOT_CONNECTED;
    }

    try {
        PackData pack_data;
        Send(pack_data.DisconnectKvm());
        StopHeartbeat();
        Disconnect();
    } catch (const std::exception& e) {
        LogMessage(std::string("Exception in CloseKvm: ") + e.what());
        if (errorHandler_) {
            errorHandler_(e);
        }
        return E_ERR;
    }
    
    isConnected_ = false;
    LogMessage("Close KVM successfully.");
    return E_OK;
}

void KvmClient::OnClose(const websocket::close_reason& cr) {
    isConnected_ = false;

    if (closeHandler_) {
        closeHandler_(cr.code);
    }
}

void KvmClient::OnError(const std::exception& error) {
    isConnected_ = false;

    if (authManager_) {
        authManager_->HttpDeleteSession();
    }
    if (errorHandler_) {
        errorHandler_(error);
    }
}

void KvmClient::LogMessage(const std::string& message) {
    if (logHandler_) {
        logHandler_(message);
    }
}

void KvmClient::OnMessage(const std::string& message) {
    if (message.empty()) {
        LogMessage("Received empty message.");
        return;
    }

    KVMMessage kvmMsg;
    if (!kvmMsg.Unpack(message)) {
        LogMessage("Failed to unpack message.");
        return;
    }

    switch (kvmMsg.GetCmdType()) {
    case CMD_NEGOTIATE_VERSION_RSP_S:
    case CMD_CONNECT_RSP_S:
        ProcessConnectRsp(kvmMsg.GetBody());
        break;
    case CMD_SEND_IMAGE_REQ_S:
        ProcessImageData(kvmMsg.GetBody());
        break;
    default:
        break;
    }
}

void KvmClient::ProcessConnectRsp(const std::vector<uint8_t>& body) {
    if (body.size() != 1) {
        LogMessage("Invalid response size.");
        return;
    }

    uint8_t rspCode = body[0];
    switch (rspCode) {
    case 0:
        LogMessage("Connect successfully.");
        break;
    case 1:
        LogMessage("Connect failed.");
        break;
    default:
        LogMessage("Unknown response code.");
        break;
    }
}

void KvmClient::ProcessImageData(const std::vector<uint8_t>& body) {
}