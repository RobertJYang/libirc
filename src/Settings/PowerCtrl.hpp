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
// Description: 电源控制

#ifndef POWER_CTRL_HPP
#define POWER_CTRL_HPP

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <iostream>
#include <stdexcept>
#include "KvmClient.hpp"

class PowerCtrl {
private:
    std::pair<int, std::vector<uint8_t>> SendPowerCtrlReq(const std::vector<uint8_t>& body);
    void RecvPowerCtrlRsp(const std::vector<uint8_t>& body);

public:
    explicit PowerCtrl(KvmClient& client);
    ~PowerCtrl();

    KvmClient& client_;
    std::mutex powerControlMutex_; // 防止上下电操作重入
    std::condition_variable powerControlCv_;
    uint8_t powerControlRsp_;
};

#endif // POWER_CTRL_HPP