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

#include "create_session.hpp"
static const char* g_createSessionUri = "/UI/REST/KvmHandler";

ClientAuthentication::ClientAuthentication(const char* userName, const char* passWord)
    : ClientBaseHttp(userName, passWord, g_createSessionUri), succRes_({}), lastSuccToken_(""),
    lastSuccSessionId_("")
{
    ResetHttpCall();
}

ClientAuthentication::~ClientAuthentication() {}

std::string ClientAuthentication::GetReqBody(const char* kvmMode)
{
    try {
        boost::json::object obj_body;
        obj_body["check_pwd"] = passWord_;
        obj_body["logtype"] = "1";
        obj_body["user_name"] = userName_;
        obj_body["func"] = "DirectKVM";
        obj_body["IsKvmApp"] = "1";
        obj_body["KvmMode"] = kvmMode;
        boost::json::value json_body(obj_body);
        std::string body = boost::json::serialize(json_body);
        return body;
    } catch (...) {
        throw;
    }
}

bool ClientAuthentication::CreateSessionFromWeb(const char* host, const char* port, const char* body)
{
    try {
        return ClientBaseHttp::Call(host, port, body, boost::beast::http::verb::post);
    } catch (...) {
        throw;
    }
}

void ClientAuthentication::ParseSuccInfo()
{
    try {
        auto token = (*resObj_)["Token"];
        succRes_.token = token.as_string().c_str();
        lastSuccToken_ = token.as_string().c_str();
        auto kvmPort = (*resObj_)["KvmPort"];
        succRes_.kvmPort = kvmPort.as_int64();
        auto title = (*resObj_)["Title"];
        succRes_.title = title.as_string().c_str();
        auto sessionId = (*resObj_)["SessionId"];
        succRes_.sessionId = sessionId.as_string().c_str();
        lastSuccSessionId_ = sessionId.as_string().c_str();
        auto kvmIp = (*resObj_)["KvmIP"];
        succRes_.kvmIp = kvmIp.as_string().c_str();
        auto privilege = (*resObj_)["Privilege"];
        if (privilege.is_array()) {
            auto privilegeArray = privilege.as_array();
            for (auto it = privilegeArray.begin(); it != privilegeArray.end(); ++it) {
                auto plg = it->as_string();
                succRes_.privilege.push_back(plg.c_str());
            }
        }
    } catch (...) {
        throw;
    }
}

void ClientAuthentication::ResetSuccRes()
{
    succRes_.title = "";
    succRes_.sessionId = "";
    succRes_.kvmIp = "";
    succRes_.token = "";
    succRes_.kvmPort = 0;
    succRes_.privilege.clear();
}

HttpSuccInfo ClientAuthentication::GetSuccInfo()
{
    return succRes_;
}

const char* ClientAuthentication::GetToken()
{
    return lastSuccToken_;
}

const char* ClientAuthentication::GetSessionId()
{
    return lastSuccSessionId_;
}