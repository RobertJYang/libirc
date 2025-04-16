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
#include "base_http.hpp"

ClientBaseHttp::ClientBaseHttp(const char* userName, const char* passWord)
    : ctx_ { boost::asio::ssl::context::tlsv13_client }, stream_(ioc_, ctx_), failRes_({})
    , userName_(userName), passWord_(passWord) {
    // 默认加载系统证书
    ctx_.set_default_verify_paths();
    ResetHttpCall();
}

ClientBaseHttp::ClientBaseHttp(const char* userName, const char* passWord, const char* uri)
    : uri_(uri), ctx_ { boost::asio::ssl::context::tlsv13_client }, stream_(ioc_, ctx_), resObj_(NULL),
    failRes_({}), httpResult_(boost::beast::http::status::unknown), userName_(userName), passWord_(passWord) {
    ctx_.set_default_verify_paths();
    ResetHttpCall();
}

ClientBaseHttp::~ClientBaseHttp() {}

bool ClientBaseHttp::Call(const char* host, const char* port, const char* body, boost::beast::http::verb httpMethod)
{
    // 一个基于boost的使用TLS通信的HTTP请求过程
    // 该过程作为模板方法
    try {
        // 每次请求先重置派生类中用于存放响应体信息的成员变量
        ResetHttpCall();
        // 创建HTTP请求
        boost::beast::http::request<boost::beast::http::string_body> req = GetRequest(host, body, httpMethod);
        // 创建TCP域名解析器
        boost::asio::ip::tcp::resolver resolver(ioc_);
        // 解析域名
        auto const results = resolver.resolve(host, port);
        // asio的异步连接
        boost::asio::connect(stream_.next_layer(), results.begin(), results.end());
        // ssl握手
        stream_.handshake(boost::asio::ssl::stream_base::client);
        // 发送请求
        boost::beast::http::write(stream_, req);
        // 接收响应
        boost::beast::flat_buffer buffer;
        boost::beast::http::response<boost::beast::http::dynamic_body> res;
        boost::beast::http::read(stream_, buffer, res);
        // 关闭SSL层，断开连接
        CloseStream();
        // 解析响应体
        ParseResponse(res);
        return true;
    } catch (...) {
        throw;
    }
}

std::string ClientBaseHttp::GetEncodeAuth()
{
    try {
        std::string authStr = "";
        authStr.append(userName_);
        authStr.append(":");
        authStr.append(passWord_);
        std::string dest;
        dest.resize(boost::beast::detail::base64::encoded_size(authStr.size()));
        dest.resize(boost::beast::detail::base64::encode(&dest[0], authStr.data(),
            authStr.size()));
        std::string auth = "Basic " + dest;
        return auth;
    } catch (...) {
        throw;
    }
}

boost::beast::http::request<boost::beast::http::string_body> ClientBaseHttp::GetRequest(const char* host,
    const char* body, boost::beast::http::verb httpMethod)
{
    try {
        boost::beast::http::request<boost::beast::http::string_body> req
        {
            httpMethod, uri_,
            11
        };
        req.set(boost::beast::http::field::host, host);
        req.set(boost::beast::http::field::user_agent, BOOST_BEAST_VERSION_STRING);
        req.set(boost::beast::http::field::content_type, "application/json");
        std::string auth = GetEncodeAuth();
        req.set(boost::beast::http::field::authorization, auth.c_str());
        req.body() = body;
        req.prepare_payload();
        return req;
    } catch (...) {
        throw;
    }
}

void ClientBaseHttp::CloseStream()
{
    try {
        boost::system::error_code shutdown_ec, close_ec;
        auto shutdown_err = stream_.shutdown(shutdown_ec);
        auto close_err = stream_.next_layer().close(close_ec);
        if (shutdown_err != boost::asio::error::eof && shutdown_err != boost::asio::ssl::error::stream_truncated) {
            throw shutdown_err;
        }
        if (close_err) {
            throw close_err;
        }
    } catch (...) {
        throw;
    }
}

boost::json::value ClientBaseHttp::GetErrorArray(const boost::json::object* obj, const char* cmpKey)
{
    try {
        auto errRes = boost::json::string{""};
        if (!obj) {
            return errRes;
        }
        for (const auto& kv : *obj) {
            auto key = kv.key_c_str();
            boost::json::value val = kv.value();
            if (strcmp(key, cmpKey) == 0) {
                return val;
            }
        }
        return errRes;
    } catch (...) {
        throw;
    }
}

void ClientBaseHttp::ParseErrorCode(const boost::json::object& error_obj)
{
    try {
        for (const auto& error_info : error_obj) {
            auto info_key = error_info.key_c_str();
            auto info_val = error_info.value();
            if (strcmp(info_key, "code") == 0) {
                failRes_.errorCode = info_val.as_string().c_str();
            }
            if (strcmp(info_key, "message") == 0) {
                failRes_.message = info_val.as_string().c_str();
            }
        }
    } catch (...) {
        throw;
    }
}

void ClientBaseHttp::ParseErrorCodeArray(const boost::json::array& arr)
{
    try {
        for (const auto& error_kv : arr) {
            if (!error_kv.is_object()) {
                continue;
            }
            auto error_obj = error_kv.as_object();
            ParseErrorCode(error_obj);
        }
    } catch (...) {
        throw;
    }
}

void ClientBaseHttp::ParseErrorInfo()
{
    try {
        auto val = GetErrorArray(resObj_, "error");
        if (!val.is_array()) {
            return;
        }

        const auto arr = val.as_array();
        ParseErrorCodeArray(arr);
    } catch (...) {
        throw;
    }
}


void ClientBaseHttp::ParseResponse(const boost::beast::http::response<boost::beast::http::dynamic_body>& res)
{
    try {
        httpResult_ = res.result();
        std::string resBodyStr = buffers_to_string(res.body().data());

        if (strcmp(resBodyStr.c_str(), "") == 0) {
            const char* errMsg = "Response body is null";
            throw std::logic_error(errMsg);
        }

        boost::json::value resJson = boost::json::parse(resBodyStr);
        resObj_ = &resJson.as_object();

        if (httpResult_ == boost::beast::http::status::ok || httpResult_ == boost::beast::http::status::created) {
            ParseSuccInfo();
        } else {
            ParseErrorInfo();
        }

    } catch (...) {
        throw;
    }
}

void ClientBaseHttp::ResetFailRes()
{
    failRes_.errorCode = "";
    failRes_.message = "";
}

void ClientBaseHttp::ResetHttpCall()
{
    resObj_ = NULL;
    httpResult_ = boost::beast::http::status::unknown;
    ResetFailRes();
    ResetSuccRes();
}

void ClientBaseHttp::SetUri(const char* uri)
{
    uri_ = uri;
}


boost::beast::http::status ClientBaseHttp::GetCallStatus()
{
    return httpResult_;
}

HttpFailInfo ClientBaseHttp::GetFailInfo()
{
    return failRes_;
}

void ClientBaseHttp::ParseSuccInfo() {}
void ClientBaseHttp::ResetSuccRes() {}
