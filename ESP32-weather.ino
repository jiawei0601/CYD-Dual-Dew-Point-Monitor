#include <WiFi.h>
#include <DHT.h>
#include <math.h>

// 定義感測器接腳與類型
#define INDOOR_DHT_PIN 4
#define OUTDOOR_DHT_PIN 5
#define DHT_TYPE DHT22

DHT indoorDHT(INDOOR_DHT_PIN, DHT_TYPE);
DHT outdoorDHT(OUTDOOR_DHT_PIN, DHT_TYPE);

// 警告閾值 (當溫度距離露點小於此值時觸發警告，單位：攝氏度)
const float WARNING_MARGIN = 2.0; 

void setup() {
  Serial.begin(115200);
  Serial.println("初始化露點偵測系統...");
  
  indoorDHT.begin();
  outdoorDHT.begin();
}

// 計算露點溫度 (Magnus-Tetens 公式)
float calculateDewPoint(float temp, float humidity) {
  // 避免濕度為 0 導致 log(0) 錯誤
  if (humidity <= 0) humidity = 0.1;
  
  float a = 17.27;
  float b = 237.7;
  float alpha = ((a * temp) / (b + temp)) + log(humidity / 100.0);
  return (b * alpha) / (a - alpha);
}

void loop() {
  // 讀取溫濕度
  float inTemp = indoorDHT.readTemperature();
  float inHum = indoorDHT.readHumidity();
  
  float outTemp = outdoorDHT.readTemperature();
  float outHum = outdoorDHT.readHumidity();

  // 檢查是否讀取失敗
  if (isnan(inTemp) || isnan(inHum) || isnan(outTemp) || isnan(outHum)) {
    Serial.println("無法從 DHT 感測器讀取資料！請檢查接線或等待感測器穩定。");
    delay(2000);
    return;
  }

  // 計算露點
  float inDewPoint = calculateDewPoint(inTemp, inHum);
  float outDewPoint = calculateDewPoint(outTemp, outHum);

  // 輸出資訊
  Serial.println("====================================");
  Serial.printf("室內: 溫度 %.1f°C | 濕度 %.1f%% | 露點 %.1f°C\n", inTemp, inHum, inDewPoint);
  Serial.printf("室外: 溫度 %.1f°C | 濕度 %.1f%% | 露點 %.1f°C\n", outTemp, outHum, outDewPoint);

  // 返潮風險評估
  // 1. 室內現有空氣的返潮風險 (室內溫度是否接近室內露點)
  if (inTemp <= inDewPoint + WARNING_MARGIN) {
    Serial.println("[警告] 室內目前有返潮風險！(室內溫度接近室內空氣露點)");
  }
  
  // 2. 開窗引入室外空氣的返潮風險 (室內物體溫度接近室外露點)
  // 春季南風天時，室內牆壁/金屬溫度通常接近室內氣溫。
  // 若室內溫度低於室外高濕熱空氣的露點，一開窗濕熱空氣遇到冷物體就會凝水生鏽。
  if (inTemp <= outDewPoint) {
    Serial.println("[危險] 絕對不要開窗！室內物體溫度低於室外露點，開窗將導致嚴重返潮結露！");
  } else if (inTemp <= outDewPoint + WARNING_MARGIN) {
    Serial.println("[警告] 不建議開窗，室外濕熱空氣進入後遇到較冷物體有極大結露風險。");
  } else {
    Serial.println("[安全] 目前室內外條件不易產生返潮，可視情況通風。");
  }
  Serial.println("====================================");

  delay(5000); // 延遲 5 秒後再次測量
}
