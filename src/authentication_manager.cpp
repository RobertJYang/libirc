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

#include <stdexcept>
#include "authentication_manager.hpp"

AuthenticationManager::AuthenticationManager(const char* host, const char* port, const char* user_name,
    const char* passWord): host_(host), port_(port)
    , authSessionCreator_(new ClientAuthentication(user_name, passWord))
    , sessionDeleter_(new DeleteSession(user_name, passWord))
{
}

AuthenticationManager::~AuthenticationManager()
{
    delete sessionDeleter_;
    delete authSessionCreator_;
}

bool AuthenticationManager::HttpCreateSession(const char* kvmMode)
{
    try {
        std::string body = authSessionCreator_->GetReqBody(kvmMode);
        return authSessionCreator_->CreateSessionFromWeb(host_, port_, body.c_str());
    } catch (...) {
        throw;
    }
}

bool AuthenticationManager::HttpDeleteSession()
{
    using status = boost::beast::http::status;
    try {
        auto res = authSessionCreator_->GetCallStatus();
        if (res == status::unknown) {
            const char* errMsg = "Need to create a session first";
            throw std::logic_error(errMsg);
        }
        if (res != status::ok && res != status::created && res != status::accepted && res != status::bad_request) {
            const char* errMsg = "No session can delete";
            throw std::logic_error(errMsg);
        }
        if (res == status::bad_request) {
            auto info = GetCreateSessionResultInfo();
            const HttpFailInfo* pFailType = boost::get<HttpFailInfo>(&info);
            if (strcmp(pFailType->errorCode, "SessionModeIsExclusive") != 0) {
                throw std::logic_error(pFailType->errorCode);
            }
        }
        auto sessionId = authSessionCreator_->GetSessionId();
        // 别人创建的会话，自己取不到sessionId，是不能删除的
        if (strcmp(sessionId, "") == 0) {
            const char* errMsg = "The current session was not created by oneself";
            throw std::logic_error(errMsg);
        }
        std::string deleteUri = "/redfish/v1/SessionService/Sessions/";
        deleteUri.append(sessionId);
        sessionDeleter_->SetUri(deleteUri.c_str());
        std::string body = sessionDeleter_->GetReqBody();
        auto result = sessionDeleter_->DeleteSessionFromWeb(host_, port_, body.c_str());

        if (!result) {
            const char* errMsg = "HTTP request returns failure without exception";
            throw std::logic_error(errMsg);
        }
        // 删除会话后，把原会话的信息重置
        authSessionCreator_->ResetHttpCall();
        return true;
    } catch (...) {
        throw;
    }
}

HttpResInfo AuthenticationManager::GetCreateSessionResultInfo()
{
    using status = boost::beast::http::status;
    try {
        auto res = authSessionCreator_->GetCallStatus();
        if (res == status::unknown || (res != status::ok && res != status::created && res != status::accepted)) {
            return authSessionCreator_->GetFailInfo();
        }
        return authSessionCreator_->GetSuccInfo();
    } catch (...) {
        throw;
    }
}

boost::beast::http::status AuthenticationManager::GetCreateStatus()
{
    return authSessionCreator_->GetCallStatus();
}

boost::beast::http::status AuthenticationManager::GetDeleteStatus()
{
    return sessionDeleter_->GetCallStatus();
}

const char* AuthenticationManager::GetSessionToken()
{
    using status = boost::beast::http::status;
    try {
        auto res = authSessionCreator_->GetCallStatus();
        if (res == status::unknown) {
            return "";
        }
        if (res != status::ok && res != status::created && res != status::accepted && res != status::bad_request) {
            return "";
        }
        if (res == status::bad_request) {
            auto info = GetCreateSessionResultInfo();
            const HttpFailInfo* pFailType = boost::get<HttpFailInfo>(&info);
            if (strcmp(pFailType->errorCode, "SessionModeIsExclusive") != 0) {
                return "";
            }
        }
        return authSessionCreator_->GetToken();
    } catch (...) {
        throw;
    }
}