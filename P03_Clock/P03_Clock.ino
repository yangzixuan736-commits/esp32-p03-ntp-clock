#include "Board.h"
#include "Settings.h"
#include <WiFi.h>
#include <time.h>

int alarmHour = ALARM_HOUR, alarmMinute = ALARM_MINUTE;
bool alarmEnabled = ENABLE_ALARM, chimeEnabled = ENABLE_CHIME;
bool preview = false, ringing = false, ntpStarted = false;
uint32_t lastRetry = 0, previewAt = 0, ringAt = 0, lastBeep = 0, lastLog = 0;
time_t lastMinute = 0;

void showOptions() {
  // 绿灯代表闹钟，蓝灯代表整点报时，两者都开时呈青色。
  board::color(0, alarmEnabled ? 16 : 0, chimeEnabled ? 16 : 0);
  Serial.printf("Alarm %02d:%02d %s   chime %s\n", alarmHour, alarmMinute,
                alarmEnabled ? "ON" : "OFF", chimeEnabled ? "ON" : "OFF");
}

void serviceNetwork(uint32_t now) {
  if (!SSID[0]) return;
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted) {
      configTime(UTC_OFFSET_SECONDS, 0, "ntp.aliyun.com", "pool.ntp.org", "time.cloudflare.com");
      ntpStarted = true;
      Serial.println("Wi-Fi connected. Waiting for network time...");
    }
  } else if (now - lastRetry >= 20000) {
    lastRetry = now;
    WiFi.reconnect();
  }
}

void handleButtons(uint32_t now) {
  bool k1 = board::pressed(0), k2 = board::pressed(1);
  bool k3 = board::pressed(2), k4 = board::pressed(3);
  if (!(k1 || k2 || k3 || k4)) return;
  if (ringing) {
    ringing = false;
    showOptions();
    return;  // 停铃时不改变闹钟设置
  }
  if (k1) alarmEnabled = !alarmEnabled;
  if (k2) alarmHour = (alarmHour + 1) % 24;
  if (k3) alarmMinute = (alarmMinute + 1) % 60;
  if (k4) chimeEnabled = !chimeEnabled;
  preview = true;
  previewAt = now;
  showOptions();
}

void setup() {
  Serial.begin(115200);
  board::beginKeys();
  board::beginDisplay();
  board::beginPixels();
  board::dashes();
  showOptions();
  if (SSID[0]) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(SSID, PASS);
    lastRetry = millis();
  } else {
    Serial.println("Fill SSID and PASS in Settings.h first.");
  }
}

void loop() {
  uint32_t now = millis();
  serviceNetwork(now);
  handleButtons(now);
  if (now - previewAt >= 2500) preview = false;

  // 未对时前不触发闹钟。校时后短暂断网仍使用 ESP32 系统时钟。
  time_t epoch = time(nullptr);
  struct tm local = {};
  bool valid = ntpStarted && epoch >= 1704067200 && localtime_r(&epoch, &local);
  if (valid && epoch / 60 != lastMinute) {
    lastMinute = epoch / 60;
    // 只在进入新分钟的前几秒判断，避免首次对时后补响。
    if (local.tm_sec <= 3) {
      if (alarmEnabled && local.tm_hour == alarmHour && local.tm_min == alarmMinute) {
        ringing = true;
        ringAt = now;
        lastBeep = now - 800UL;
        preview = false;
        board::color(24, 0, 0);
        Serial.println("ALARM: press any key to stop");
      } else if (chimeEnabled && local.tm_min == 0) {
        board::beep(1047, 240);
        Serial.println("Hourly chime");
      }
    }
  }
  if (ringing && now - ringAt >= 30000) {
    ringing = false;
    showOptions();
  }
  if (ringing && now - lastBeep >= 800) {
    lastBeep = now;
    board::beep(1760, 180);
  }

  if (preview) board::showTime(alarmHour, alarmMinute);
  else if (valid) board::showTime(local.tm_hour, local.tm_min);
  else board::dashes();

  if (now - lastLog >= 5000) {
    lastLog = now;
    if (!SSID[0]) Serial.println("Set SSID and PASS in Settings.h");
    else if (valid) Serial.printf("%02d:%02d:%02d   Wi-Fi %s\n", local.tm_hour,
                                  local.tm_min, local.tm_sec,
                                  WiFi.status() == WL_CONNECTED ? "online" : "offline");
    else Serial.println(WiFi.status() == WL_CONNECTED ? "Waiting for NTP" : "Connecting to Wi-Fi");
  }
  delay(10);
}
