#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <math.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include <ArduinoJson.h> // 必須安裝 ArduinoJson 函式庫

// 填寫與室外機相同的 WiFi 資訊
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// 填入室外機在 Serial 監控視窗中顯示的 IP 位址
const char* outdoorNodeUrl = "http://192.168.1.100/data"; 

TFT_eSPI tft = TFT_eSPI(); 

#define INDOOR_DHT_PIN 21
#define DHT_TYPE DHT22
DHT indoorDHT(INDOOR_DHT_PIN, DHT_TYPE);

const float WARNING_MARGIN = 2.0; 
unsigned long lastUpdate = 0;

void setup() {
  Serial.begin(115200);
  
  // 初始化 CYD 螢幕
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println("室內主機初始化中...");

  indoorDHT.begin();

  // 連線到 WiFi
  WiFi.begin(ssid, password);
  tft.println("連接 WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  tft.println("WiFi 已連接!");
  delay(1000);
}

// 計算露點溫度 (Magnus-Tetens 公式)
float calculateDewPoint(float temp, float humidity) {
  if (humidity <= 0) humidity = 0.1;
  float a = 17.27;
  float b = 237.7;
  float alpha = ((a * temp) / (b + temp)) + log(humidity / 100.0);
  return (b * alpha) / (a - alpha);
}

void loop() {
  // 每 5 秒更新一次
  if (millis() - lastUpdate < 5000 && lastUpdate != 0) return;
  lastUpdate = millis();

  float inTemp = indoorDHT.readTemperature();
  float inHum = indoorDHT.readHumidity();
  float outTemp = NAN;
  float outHum = NAN;

  // 從室外機抓取資料 (HTTP GET)
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(outdoorNodeUrl);
    int httpResponseCode = http.GET();
    
    if (httpResponseCode > 0) {
      String payload = http.getString();
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload);
      
      if (!error) {
        outTemp = doc["temp"];
        outHum = doc["hum"];
      }
    }
    http.end();
  }

  // 清除畫面準備重繪
  tft.fillScreen(TFT_BLACK);
  tft.setCursor(10, 10);

  if (isnan(inTemp) || isnan(inHum)) {
    tft.setTextColor(TFT_RED, TFT_BLACK);
    tft.println("室內感測器異常!");
    return;
  }

  float inDewPoint = calculateDewPoint(inTemp, inHum);
  float outDewPoint = 0;
  bool outValid = !isnan(outTemp) && !isnan(outHum);
  if(outValid) outDewPoint = calculateDewPoint(outTemp, outHum);

  // === 繪製 UI 畫面 ===
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.printf("室內: %.1fC | %.1f%%\n", inTemp, inHum);
  tft.printf("露點: %.1fC\n\n", inDewPoint);
  
  if (outValid) {
    tft.printf("室外: %.1fC | %.1f%%\n", outTemp, outHum);
    tft.printf("露點: %.1fC\n\n", outDewPoint);

    tft.setTextSize(3); 
    if (inTemp <= outDewPoint) {
      tft.setTextColor(TFT_WHITE, TFT_RED);
      tft.println("危險: 嚴禁開窗!");
      tft.setTextSize(2);
      tft.println("室溫過低,將嚴重結露");
    } else if (inTemp <= outDewPoint + WARNING_MARGIN) {
      tft.setTextColor(TFT_BLACK, TFT_YELLOW);
      tft.println("警告: 不宜開窗!");
      tft.setTextSize(2);
      tft.println("有結露生鏽風險");
    } else {
      tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
      tft.println("安全: 無返潮風險");
    }
  } else {
    // 抓不到室外機資料
    tft.setTextColor(TFT_RED, TFT_BLACK);
    tft.println("室外機連線失敗...");
    tft.setTextSize(2);
    tft.println("請檢查 WiFi 或室外機 IP");
  }
}
