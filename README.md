# ESP32 露點與返潮偵測系統 (雙機 WiFi 連線版)

這是一個基於 **雙 CYD (Cheap Yellow Display)** 與 DHT22 開發的露點偵測系統。
為了解決跨室內外拉線困難的問題，本版本採用**兩台主機透過家中同一 WiFi 網域傳輸資料**的架構。

## 為什麼需要雙機架構？

實體拉線將感測器放到室外（例如窗外）往往需要破壞紗窗或受限於線長。
採用雙機架構：
1. **室外機 (Outdoor Node)**：負責放在陽台或窗外，單純讀取室外溫濕度，並透過 WiFi 建立一個輕量的 Web Server 廣播資料。
2. **室內主機 (Indoor Main)**：放在室內桌面或防潮箱旁，讀取室內溫濕度，透過 WiFi 每 5 秒向室外機抓取資料。同時負責計算露點、判斷返潮風險，並將結果顯示在 CYD 的觸控螢幕上。

## 硬體需求

1. ESP32-2432S028R (俗稱 CYD) 開發板 x 2 台
2. DHT22 溫濕度感測器 x 2 個
3. 行動電源或 USB 供電器 x 2 個

## 接線說明

室外機與室內機皆採用 CYD 背後/側面的擴充排針 (CN1) 來連接 DHT22：

| DHT22 腳位 | CYD 擴充腳位 | 說明 |
| :--- | :--- | :--- |
| VCC | 3.3V | 供電 |
| DATA | IO 21 | 數據讀取 |
| GND | GND | 接地 |

*(注意：若 DHT22 模組沒有內建提升電阻，DATA 腳位與 VCC 之間需接一顆 4.7k ~ 10k 歐姆的電阻)*

## 軟體設定步驟

### 1. 燒錄室外機 (`Outdoor_Node`)
1. 開啟 `Outdoor_Node/Outdoor_Node.ino`
2. 將程式碼中的 `YOUR_WIFI_SSID` 與 `YOUR_WIFI_PASSWORD` 替換為您的 WiFi 資訊。
3. 燒錄至第一台 CYD。
4. 打開 Serial 監控視窗，等待連線成功後，**記下畫面上顯示的「室外機 IP 位址」** (例如 `192.168.1.100`)。
5. 將此 CYD 移至戶外並插電。

### 2. 燒錄室內機 (`Indoor_Main`)
1. 開啟 `Indoor_Main/Indoor_Main.ino`
2. 同樣填入 WiFi 資訊。
3. 將剛剛記下的 IP 填入程式碼中的 `outdoorNodeUrl` 變數 (例如 `"http://192.168.1.100/data"`)。
4. 確認 Arduino IDE 中有安裝 `ArduinoJson` 與 `TFT_eSPI` 函式庫。
5. 燒錄至第二台 CYD。
6. 完成！室內主機將會在螢幕上顯示雙方資料與開窗警告。
