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
// Description: 实现kvm客户端认证提供删除会话的能力

#include "delete_session.hpp"

DeleteSession::DeleteSession(const char* userName, const char* passWord): ClientBaseHttp(userName, passWord)
{
    ResetHttpCall();
}

DeleteSession::~DeleteSession() {}

std::string DeleteSession::GetReqBody()
{
    try {
        boost::json::object obj_body;
        obj_body["UserName"] = userName_;
        obj_body["Password"] = passWord_;
        boost::json::value json_body(obj_body);
        std::string body = boost::json::serialize(json_body);
        return body;
    } catch (...) {
        throw;
    }
}

bool DeleteSession::DeleteSessionFromWeb(const char* host, const char* port, const char* body)
{
    try {
        return ClientBaseHttp::Call(host, port, body, boost::beast::http::verb::delete_);
    } catch (...) {
        throw;
    }
}
