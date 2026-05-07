#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

// 填寫您的 WiFi 資訊
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// CYD 常見的擴充腳位 (例如 IO21 或 IO22)
#define OUTDOOR_DHT_PIN 21
#define DHT_TYPE DHT22
DHT outdoorDHT(OUTDOOR_DHT_PIN, DHT_TYPE);

WebServer server(80);

void handleData() {
  float temp = outdoorDHT.readTemperature();
  float hum = outdoorDHT.readHumidity();
  
  if (isnan(temp) || isnan(hum)) {
    server.send(500, "application/json", "{\"error\":\"Sensor Error\"}");
    return;
  }
  
  // 組裝 JSON 格式回應 (例如: {"temp":25.5,"hum":80.0})
  String json = "{\"temp\":" + String(temp) + ",\"hum\":" + String(hum) + "}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  outdoorDHT.begin();

  // 連線到 WiFi
  WiFi.begin(ssid, password);
  Serial.print("連線至 WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi 連線成功!");
  
  // 顯示這台室外機的 IP 位址
  Serial.print("室外機 IP 位址: ");
  Serial.println(WiFi.localIP()); 
  // IMPORTANT: 請記下這個 IP，並填入 Indoor_Main.ino 之中

  // 設定路由與啟動伺服器
  server.on("/data", HTTP_GET, handleData);
  server.begin();
  Serial.println("Web 伺服器啟動完成");
}

void loop() {
  server.handleClient();
}
