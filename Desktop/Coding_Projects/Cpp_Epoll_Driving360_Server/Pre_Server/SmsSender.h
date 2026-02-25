#pragma once
#include <string>

// 短信发送封装
class SmsSender
{
public:
    // mobile 写用户的手机号码
    // code 是 4 位验证码
    // 返回 true 表示互亿无线接口返回 code=2（提交成功）
    static bool sendVCode(const std::string& mobile, const std::string& code);
};
