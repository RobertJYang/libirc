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
// Description: 系统启动项设置

#include "BootOptionManager.hpp"

BootOptionManager::BootOptionManager(KvmClient& client) : client_(client) {
    client.RegisterSendMessageHandler(CMD_GET_BOOT_OPTION_REQ_C, [this](const std::vector<uint8_t>& body) {
        return SendGetBootOptionReq(body);
    });

    client.RegisterRecvMessageHandler(CMD_GET_BOOT_OPTION_RSP_S, [this](const std::vector<uint8_t>& body) {
        RecvGetBootOptionRsp(body);
    });

    client.RegisterSendMessageHandler(CMD_SET_BOOT_OPTION_REQ_C, [this](const std::vector<uint8_t>& body) {
        return SendSetBootOptionReq(body);
    });

    client.RegisterRecvMessageHandler(CMD_SET_BOOT_OPTION_RSP_S, [this](const std::vector<uint8_t>& body) {
        RecvSetBootOptionRsp(body);
    });
}
BootOptionManager::~BootOptionManager() = default;

std::pair<int, std::vector<uint8_t>> BootOptionManager::SendGetBootOptionReq(const std::vector<uint8_t>& body) {
    try {
        // 发送连接请求后，等待服务端的响应
        std::unique_lock<std::mutex> rspLock(getBootOptionMutex_);

        getBootOptionRsp_ = 0xff; // 查询前置成无效值
        PackData pack_data;
        client_.Send(pack_data.GetBootOption());
        if (!getBootOptionCv_.wait_for(rspLock, std::chrono::seconds(RESPONSE_TIMEOUT),
            [this]() { return getBootOptionRsp_ != 0xff; })) {
                client_.LogMessage("GetBootOption: Timeout waiting for response.");
            return {E_TIMEOUT, {}};
        }

        if (static_cast<BootOption>(getBootOptionRsp_) > BootOption::BiosSetup) {
            client_.LogMessage("GetBootOption: Invalid response.");
            return {E_ERR, {}};
        }

        return {E_OK, {getBootOptionRsp_}};

    } catch(const std::exception& e) {
        client_.LogMessage(std::string("Exception in GetBootOption: ") + e.what());
        return {E_ERR, {}};
    }
}

void BootOptionManager::RecvGetBootOptionRsp(const std::vector<uint8_t>& body) {
    if (body.size() != 1) {
        client_.LogMessage("GetBootOption: Invalid response size.");
        getBootOptionRsp_ = E_ERR; // 失败设置为无效值
        return;
    }

    uint8_t rspCode = body[0];
    std::lock_guard<std::mutex> lock(getBootOptionMutex_);
    getBootOptionRsp_ = rspCode; // 根据响应码设置结果
    getBootOptionCv_.notify_one(); // 通知等待的线程
}

std::pair<int, std::vector<uint8_t>> BootOptionManager::SendSetBootOptionReq(const std::vector<uint8_t>& body) {
    try {
        // 发送连接请求后，等待服务端的响应
        std::unique_lock<std::mutex> rspLock(setBootOptionMutex_);

        setBootOptionRsp_ = 0xff; // 查询前置成无效值
        PackData pack_data;
        client_.Send(pack_data.SetBootOption(body));
        if (!setBootOptionCv_.wait_for(rspLock, std::chrono::seconds(RESPONSE_TIMEOUT),
            [this]() { return setBootOptionRsp_ != 0xff; })) {
                client_.LogMessage("SetBootOption: Timeout waiting for response.");
            return {E_TIMEOUT, {}};
        }

        const int retCodeNoPriv = 2;
        if (setBootOptionRsp_ == 0) {
            return {E_OK, {setBootOptionRsp_}};
        } else if (setBootOptionRsp_ == retCodeNoPriv) {
            return {E_INSUFFICIENT_PRIVILEGE, {}};
        } else {
            return {E_ERR, {}};
        }
    } catch(const std::exception& e) {
        client_.LogMessage(std::string("Exception in SetBootOption: ") + e.what());
        return {E_ERR, {}};
    }
}

void BootOptionManager::RecvSetBootOptionRsp(const std::vector<uint8_t>& body) {
    if (body.size() != 1) {
        client_.LogMessage("SetBootOption: Invalid response size.");
        getBootOptionRsp_ = E_ERR; // 失败设置为无效值
        return;
    }

    uint8_t rspCode = body[0];
    std::lock_guard<std::mutex> lock(setBootOptionMutex_);
    setBootOptionRsp_ = rspCode; // 根据响应码设置结果
    setBootOptionCv_.notify_one(); // 通知等待的线程
}
