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
// Description: 实现kvm客户端认证提供创建会话的能力
#pragma once

#include <vector>
#include "base_http.hpp"

using HttpSuccInfo = struct {
    const char* title;
    const char* sessionId;
    const char* token;
    std::int64_t kvmPort;
    std::string kvmIp;
    std::vector<std::string> privilege;
};

class ClientAuthentication : public ClientBaseHttp {

public:
    explicit ClientAuthentication(const char* userName, const char* passWord);
    ~ClientAuthentication() override;

    // 取得请求体body
    std::string GetReqBody(const char* kvmMode);
    // 创建会话
    bool CreateSessionFromWeb(const char* host, const char* port, const char* body);
    HttpSuccInfo GetSuccInfo();
    const char* GetToken();
    const char* GetSessionId();

private:
    void ParseSuccInfo() override;
    void ResetSuccRes() override;

private:
    HttpSuccInfo succRes_;
    const char* lastSuccToken_;
    const char* lastSuccSessionId_;
};
