#pragma once

// 仅在自己的电脑上填写。分享项目之前，请清空网络名称和密码。
constexpr char SSID[] = "";
constexpr char PASS[] = "";

// 北京时间 UTC+8，全天使用 24 小时制。
constexpr long UTC_OFFSET_SECONDS = 8L * 3600;
constexpr int ALARM_HOUR = 7;        // 0～23
constexpr int ALARM_MINUTE = 30;     // 0～59
constexpr bool ENABLE_ALARM = false;
constexpr bool ENABLE_CHIME = false;
static_assert(ALARM_HOUR >= 0 && ALARM_HOUR <= 23, "Alarm hour must be 0..23");
static_assert(ALARM_MINUTE >= 0 && ALARM_MINUTE <= 59, "Alarm minute must be 0..59");
