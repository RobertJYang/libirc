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
// Description: 图像消息处理

#include "ImageProcess.hpp"

ImageProcess::ImageProcess(KvmClient& client) {
    // 注册图像数据处理函数
    client.RegisterRecvMessageHandler(CMD_SEND_IMAGE_REQ_S, [this](const std::vector<uint8_t>& body) {
        ProcessImageData(body);
    });
}
ImageProcess::~ImageProcess() = default;

void ImageProcess::ProcessImageData(const std::vector<uint8_t>& body) {
    // 处理图像数据
    // 这里可以添加图像处理的逻辑
}
