#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

#define WIFI_SSID     "wlsekdus"
#define WIFI_PASSWORD "ekdus0913"
#define API_KEY       "AIzaSyBi82LAVxqZ7YvMaRLtV0xCDpAMhwtIT1I"
#define DATABASE_URL  "https://library-seat-838fc-default-rtdb.asia-southeast1.firebasedatabase.app"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("WiFi 연결중");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    yield();
    Serial.print(".");
  }
  Serial.println(" 연결 완료");

  configTime(9 * 3600, 0, "pool.ntp.org", "time.google.com");
  Serial.print("시간 동기화중");
  int tryCount = 0;
  while (time(nullptr) < 100000 && tryCount < 20) {
    delay(500);
    yield(); // watchdog 방지
    Serial.print(".");
    tryCount++;
  }
  if (time(nullptr) < 100000) {
    Serial.println(" 동기화 실패!");
  } else {
    Serial.println(" 동기화 완료");
  }

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  Firebase.signUp(&config, &auth, "", "");
  config.token_status_callback = tokenStatusCallback;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.print("Firebase 준비중");
  while (!Firebase.ready()) {
    delay(300);
    yield();
    Serial.print(".");
  }
  Serial.println(" 준비 완료");
}

void loop() {
  if (Serial2.available()) {
    String line = Serial2.readStringUntil('\n');
    line.trim();

    int vals[3], idx = 0;
    char buf[32];
    line.toCharArray(buf, 32);
    char *tok = strtok(buf, ",");
    while (tok != NULL && idx < 3) {
      vals[idx++] = atoi(tok);
      tok = strtok(NULL, ",");
    }

    if (idx == 3 && Firebase.ready()) {
      static unsigned long lastUpload = 0;
      if (millis() - lastUpload > 1000) {
        Firebase.RTDB.setInt(&fbdo, "seats/seat1/pressure", vals[0]);
        Firebase.RTDB.setInt(&fbdo, "seats/seat1/motion",   vals[1]);
        Firebase.RTDB.setInt(&fbdo, "seats/seat1/status",   vals[2]);
        Serial.print("seat1 업데이트: status=");
        Serial.println(vals[2]);
        lastUpload = millis();
      }
    }
  }
}