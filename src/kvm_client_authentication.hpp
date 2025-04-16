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
// Description: 实现kvm客户端认证
#ifndef KVM_CLIENT_LOGIN_HPP
#define KVM_CLIENT_LOGIN_HPP

#include <string>
#include <boost/beast/http.hpp>

class ClientAuthentication {
public:
    std::string getSessionFromWeb(const std::string& host, const int port, const std::string& body);

    std::string getReqBody(const std::string& user_name, const std::string& passWord, const std::string& kvmMode);
};

#endif