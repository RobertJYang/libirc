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
#include <exception>
#include <iostream>
#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/asio/ssl/verify_mode.hpp>
#include <boost/beast/http/message.hpp>
#include <boost/beast/http/string_body.hpp>
#include <boost/json/impl/serialize.ipp>
#include <boost/json/object.hpp>
#include <boost/system/detail/error_code.hpp>
#include <boost/beast/version.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio.hpp>
#include <boost/beast/core/buffers_to_string.hpp>
#include <boost/json/src.hpp>
#include "kvm_client_authentication.hpp"
#include "boost/asio/ssl/stream_base.hpp"

std::string ClientAuthentication::getReqBody(const std::string& user_name, const std::string& passWord,
    const std::string& kvmMode)
{
    using namespace std;
    namespace json = boost::json;
    json::object obj_body;
    obj_body["check_pwd"] = passWord.c_str();
    obj_body["logtype"] = 1;
    obj_body["user_name"] = user_name.c_str();
    obj_body["func"] = "DirectKVM";
    obj_body["IsKVMApp"] = 1;
    obj_body["KvmMode"] = kvmMode;
    json::value json_body(obj_body);
    return json::serialize(json_body);
}

std::string ClientAuthentication::getSessionFromWeb(const std::string& host, const int port, const std::string& body)
{
    using namespace std;
    namespace http = boost::beast::http;
    namespace asio = boost::asio;
    namespace ssl = asio::ssl;
    using namespace boost::beast;
    using boost::system::error_code;

    // 一个基于boost的使用TLS通信的HTTP请求过程
    try {
        // 创建HTTP POST请求
        http::request<http::string_body> req { http::verb::post, "/UI/REST/KvmHandler", 11 };
        req.set(http::field::host, host);
        req.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);
        req.set(http::field::content_type, "application/json");
        req.body() = body;
        req.prepare_payload();

        // I/O上下文
        boost::asio::io_context ioc;
        ssl::context ctx(ssl::context::tlsv12_client);
        // 创建基于SSL的TCP流
        ssl::stream<asio::ip::tcp::socket> stream(ioc, ctx);
        stream.set_verify_mode(ssl::verify_none);
        stream.handshake(ssl::stream_base::client);

        // 发送请求
        http::write(stream, req);
        // 接收响应
        flat_buffer buffer;
        http::response<http::dynamic_body> res;
        http::read(stream, buffer, res);

        // 关闭连接
        error_code ec;
        stream.shutdown(ec);
        // buffer转换成string并返回
        return buffers_to_string(res.body().data());
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
    }
    return "";
}