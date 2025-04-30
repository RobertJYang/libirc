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

KvmClient::KvmClient() {
    RegisterMessageHandler(CMD_CONNECT_RSP_S, [this](const std::vector<uint8_t>& body) {
        ProcessConnectRsp(body);
    });

    RegisterMessageHandler(CMD_GET_BOOT_OPTION_RSP_S, [this](const std::vector<uint8_t>& body) {
        handleGetBootOptionRsp(body);
    });

    RegisterMessageHandler(CMD_SET_BOOT_OPTION_RSP_S, [this](const std::vector<uint8_t>& body) {
        handleSetBootOptionRsp(body);
    });

    RegisterMessageHandler(CMD_POWER_CONTROL_RSP_S, [this](const std::vector<uint8_t>& body) {
        handlePowerControlRsp(body);
    });
}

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

int KvmClient::CreateSession(const char* host, const char* port,
    const char* userName, const char* password, const char* kvmMode) {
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

    return E_OK;
}

int KvmClient::OpenKvm(const char* host, const char* port,
    const char* userName, const char* password, const char* kvmMode) {
    
    // 防止重入
    std::lock_guard<std::mutex> lock(openKvmMutex_);

    if (isConnected_) {
        LogMessage("OpenKvm: Already connected to KVM.");
        return E_ALREADY_CONNECTED;
    }

    try {
        // 创建会话
        int sessionResult = CreateSession(host, port, userName, password, kvmMode);
        if (sessionResult != E_OK) {
            return sessionResult;
        }

        auto info = authManager_->GetCreateSessionResultInfo();
        const HttpSuccInfo* pSuccType = boost::get<HttpSuccInfo>(&info);
        Connect(host, std::to_string(pSuccType->kvmPort), "/websocket/kvm");
        std::thread t([this]() { Run(); });
        std::this_thread::sleep_for(std::chrono::seconds(1));   // 稍微等待1秒保证I/O服务已启动
        
        PackData pack_data;
        // 初始化连接响应变量
        connectRsp_ = INIT_RESPONSE_CODE;

        Send(pack_data.ConnectKvm(pSuccType->token));

        // 发送连接请求后，等待服务端的响应
        std::unique_lock<std::mutex> rspLock(connectRspMutex_);
        if (!connectRspCv_.wait_for(rspLock, std::chrono::seconds(RESPONSE_TIMEOUT),
            [this]() { return connectRsp_ != INIT_RESPONSE_CODE; })) {
            LogMessage("OpenKvm: Timeout waiting for connection response.");
            if (authManager_) {
                authManager_->HttpDeleteSession();
            }
            return E_TIMEOUT;
        }

        StartHeartbeat(std::chrono::seconds(HEARTBEAT_INTERVAL));
        t.detach();

        // 返回服务端的结果
        if (connectRsp_ == E_OK) {
            isConnected_ = true;
            LogMessage("Open KVM successfully.");
        } else {
            LogMessage("Open KVM failed.");
            Disconnect();
        }
        return connectRsp_;
    }
    catch(const std::exception& e) {
        LogMessage(std::string("Exception in OpenKvm: ") + e.what());
        Disconnect();
        OnError(e);
        return E_ERR;
    }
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

int KvmClient::GetBootOption(BootOption& option)
{
    if (!isConnected_) {
        LogMessage("Get boot option failed, for not connected to KVM.");
        return E_NOT_CONNECTED;
    }

    try {
        // 发送连接请求后，等待服务端的响应
        std::unique_lock<std::mutex> rspLock(getBootOptionMutex_);

        getBootOptionRsp_ = 0xff; // 查询前置成无效值
        PackData pack_data;
        Send(pack_data.GetBootOption());
        if (!getBootOptionCv_.wait_for(rspLock, std::chrono::seconds(RESPONSE_TIMEOUT),
            [this]() { return getBootOptionRsp_ != 0xff; })) {
            LogMessage("GetBootOption: Timeout waiting for response.");
            return E_TIMEOUT;
        }

        if (getBootOptionRsp_ > BiosSetup) {
            LogMessage("GetBootOption: Invalid response.");
            return E_ERR;
        }

        option = static_cast<BootOption>(getBootOptionRsp_);
        return E_OK;

    } catch(const std::exception& e) {
        LogMessage(std::string("Exception in GetBootOption: ") + e.what());
        return E_ERR;
    }
}

void KvmClient::handleGetBootOptionRsp(const std::vector<uint8_t>& body)
{
    if (body.size() != 1) {
        LogMessage("GetBootOption: Invalid response size.");
        getBootOptionRsp_ = E_ERR; // 失败设置为无效值
        return;
    }

    uint8_t rspCode = body[0];
    std::lock_guard<std::mutex> lock(getBootOptionMutex_);
    getBootOptionRsp_ = rspCode; // 根据响应码设置结果
    getBootOptionCv_.notify_one(); // 通知等待的线程
}

int KvmClient::SetBootOption(BootOption option)
{
    if (!isConnected_) {
        LogMessage("Set boot option failed, for not connected to KVM.");
        return E_NOT_CONNECTED;
    }

    try {
        // 发送连接请求后，等待服务端的响应
        std::unique_lock<std::mutex> rspLock(setBootOptionMutex_);

        setBootOptionRsp_ = 0xff; // 查询前置成无效值
        PackData pack_data;
        uint8_t op = option;
        Send(pack_data.SetBootOption(op));
        if (!setBootOptionCv_.wait_for(rspLock, std::chrono::seconds(RESPONSE_TIMEOUT),
            [this]() { return setBootOptionRsp_ != 0xff; })) {
            LogMessage("SetBootOption: Timeout waiting for response.");
            return E_TIMEOUT;
        }

        const int retCodeNoPriv = 2;
        if (setBootOptionRsp_ == 0) {
            return E_OK;
        } else if (setBootOptionRsp_ == retCodeNoPriv) {
            return E_INSUFFICIENT_PRIVILEGE;
        } else {
            return E_ERR;
        }
    } catch(const std::exception& e) {
        LogMessage(std::string("Exception in SetBootOption: ") + e.what());
        return E_ERR;
    }
}

void KvmClient::handleSetBootOptionRsp(const std::vector<uint8_t>& body)
{
    if (body.size() != 1) {
        LogMessage("SetBootOption: Invalid response size.");
        getBootOptionRsp_ = E_ERR; // 失败设置为无效值
        return;
    }

    uint8_t rspCode = body[0];
    std::lock_guard<std::mutex> lock(setBootOptionMutex_);
    setBootOptionRsp_ = rspCode; // 根据响应码设置结果
    setBootOptionCv_.notify_one(); // 通知等待的线程
}

int KvmClient::PowerControl(PowerControlOption option)
{
    if (!isConnected_) {
        LogMessage("Power control failed, for not connected to KVM.");
        return E_NOT_CONNECTED;
    }

    try {
        // 发送连接请求后，等待服务端的响应
        std::unique_lock<std::mutex> rspLock(powerControlMutex_);

        powerControlRsp_ = 0xff; // 查询前置成无效值
        PackData pack_data;
        uint8_t op = option;
        Send(pack_data.PowerControl(op));
        if (!powerControlCv_.wait_for(rspLock, std::chrono::seconds(RESPONSE_TIMEOUT),
            [this]() { return powerControlRsp_ != 0xff; })) {
            LogMessage("PowerControl: Timeout waiting for response.");
            return E_TIMEOUT;
        }

        const int retCodeNoPriv = 2;
        if (powerControlRsp_ == 0) {
            return E_OK;
        } else if (powerControlRsp_ == retCodeNoPriv) {
            return E_INSUFFICIENT_PRIVILEGE;
        } else {
            return E_ERR;
        }
    } catch(const std::exception& e) {
        LogMessage(std::string("Exception in SetBootOption: ") + e.what());
        return E_ERR;
    }
}

void KvmClient::handlePowerControlRsp(const std::vector<uint8_t>& body)
{
    if (body.size() != 1) {
        LogMessage("PowerControl: Invalid response size.");
        powerControlRsp_ = E_ERR; // 失败设置为无效值
        return;
    }

    uint8_t rspCode = body[0];
    std::lock_guard<std::mutex> lock(powerControlMutex_);
    powerControlRsp_ = rspCode; // 根据响应码设置结果
    powerControlCv_.notify_one(); // 通知等待的线程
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

    uint16_t cmdType = kvmMsg.GetCmdType();
    auto it = messageHandlers_.find(cmdType);
    if (it != messageHandlers_.end()) {
        // 调用注册的回调函数
        it->second(kvmMsg.GetBody());
    } else {
        LogMessage("No handler registered for command type: " + std::to_string(cmdType));
    }
}

void KvmClient::RegisterMessageHandler(uint16_t cmdType, std::function<void(const std::vector<uint8_t>&)> handler) {
    messageHandlers_[cmdType] = std::move(handler);
}

void KvmClient::ProcessConnectRsp(const std::vector<uint8_t>& body) {
    if (body.size() != 1) {
        LogMessage("Invalid response size.");
        return;
    }

    uint8_t rspCode = body[0];

    {
        std::lock_guard<std::mutex> lock(connectRspMutex_);
        connectRsp_ = (rspCode == 0) ? E_OK : E_ERR; // 根据响应码设置结果
    }
    connectRspCv_.notify_one(); // 通知等待的线程

    switch (rspCode) {
    case 0:
        LogMessage("Connect successfully.");
        break;
    case 1:
        LogMessage("Connect failed.");
        break;
    default:
        LogMessage("Unknown response code. RspCode: " + std::to_string(rspCode));
        break;
    }
}
