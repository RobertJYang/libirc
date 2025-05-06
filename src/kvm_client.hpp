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

// 系统启动项枚举类型定义
enum BootOption {
    // 无启动介质
    None = 0x00,
    // 硬盘启动
    Hdd,
    // 光驱启动
    Cd,
    // 软驱启动
    Floopy,
    // PXE启动
    Pxe,
    // BIOS设置启动
    BiosSetup
};

// 上下电控制枚举类型定义
enum PowerControlOption {
    // 上电
    On = 0x00,
    // 强制下电
    ForceOff,
    // 下电
    GracefulShutdown,
    // 强制重启
    ForceRestart,
    // 强制下电再上电
    ForcePowerCycle,
    // 安全下电再上电
    GracefulPowerCycle
};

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

    void RegisterMessageHandler(uint16_t cmdType, std::function<void(const std::vector<uint8_t>&)> handler);

    int GetBootOption(BootOption& option);
    int SetBootOption(BootOption option);
    int PowerControl(PowerControlOption option);

protected:
    void OnMessage(const std::string& message) override;
    void OnClose(const websocket::close_reason& cr) override;
    void OnError(const std::exception& error) override;

private:
    std::function<void(const std::exception&)> errorHandler_;               // 错误处理回调函数
    std::function<void(const websocket::close_reason&)> closeHandler_;      // 会话关闭处理回调函数
    std::function<void(const std::string&)> logHandler_;                    // 日志处理回调函数
    int KvmClient::CreateSession(const char* host, const char* port,
        const char* userName, const char* password, const char* kvmMode);
    void ProcessConnectRsp(const std::vector<uint8_t>& body);
    void LogMessage(const std::string& message);

    std::mutex openKvmMutex_; // 防止 OpenKvm 重入
    std::mutex connectRspMutex_; // 用于同步 OpenKvm 和 ProcessConnectRsp
    std::condition_variable connectRspCv_; // 条件变量，用于等待 ProcessConnectRsp 的结果
    int connectRsp_ = E_ERR; // 存储服务端返回的结果

    std::unique_ptr<AuthenticationManager> authManager_;
    bool isConnected_{false};  // 是否连接到KVM
    std::unordered_map<uint16_t, std::function<void(const std::vector<uint8_t>&)>> messageHandlers_; // 消息处理函数容器

    std::mutex getBootOptionMutex_; // 防止查询启动项重入
    std::mutex setBootOptionMutex_; // 防止设置启动项重入
    std::mutex powerControlMutex_; // 防止上下电操作重入
    std::condition_variable getBootOptionCv_;
    std::condition_variable setBootOptionCv_;
    std::condition_variable powerControlCv_;
    uint8_t getBootOptionRsp_; // 0xff表示失败后的无效值
    uint8_t setBootOptionRsp_;
    uint8_t powerControlRsp_;
    void handleGetBootOptionRsp(const std::vector<uint8_t>& body);
    void handleSetBootOptionRsp(const std::vector<uint8_t>& body);
    void handlePowerControlRsp(const std::vector<uint8_t>& body);
};

#endif  // KVM_CLIENT_HPP