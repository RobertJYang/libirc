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
 // Description: 实现kvm客户端认证管理

#pragma once

#include <boost/variant.hpp>
#include "create_session.hpp"
#include "delete_session.hpp"
using HttpResInfo = boost::variant<HttpSuccInfo, HttpFailInfo>;

class AuthenticationManager final{
public:
    explicit AuthenticationManager(const char* host, const char* port, const char* user_name, const char* passWord);
    virtual ~AuthenticationManager() final;
    bool HttpCreateSession(const char* kvmMode);
    bool HttpDeleteSession();
    // 获取创建会话的http请求的返回body详情
    HttpResInfo GetCreateSessionResultInfo();
    boost::beast::http::status GetCreateStatus();
    boost::beast::http::status GetDeleteStatus();
    // 获得会话的token，如果没有会话，则返回""
    const char* GetSessionToken();

private:
    const char* host_;
    const char* port_;
    ClientAuthentication* authSessionCreator_;
    DeleteSession* sessionDeleter_;
};
