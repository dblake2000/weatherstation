#include <Arduino.h>
#include <DHT.h>
#include <Adafruit_BMP280.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <SPI.h>

// ============ SETTINGS ============
const char* ssid = "LAB04"; 
const char* password = "espRx1011"; 
const char* mqtt_server = "www.yanacreations.com";

#define DHT_PIN 4
#define SOIL_PIN 32
#define BTN_NEXT 15
#define BTN_PREV 33 

// CALIBRATION: Dry = 3300, Wet = 1490. Kingston Pressure = 1012.0
int soilDry = 3300; 
int soilWet = 1490; 
float localSeaLevelPressure = 1012.0; 

// ============ STATE ============
enum PageState { DASHBOARD, INSIGHTS, SYSTEM };
PageState currentPage = DASHBOARD;
bool pageChanged = true;

DHT dht(DHT_PIN, DHT22);
Adafruit_BMP280 bmp280;
TFT_eSPI tft = TFT_eSPI(); 
WiFiClient espClient;
PubSubClient client(espClient);

float temp, hum, pres, soil, hi, alt;
unsigned long lastSensorRead = 0;
unsigned long lastMqttRetry = 0;
unsigned long lastBtnPress = 0;

#define CF_NAVY     0x000B 
#define CF_DARKGREY 0x2104 
#define CF_ORANGE   0xFD20 
#define CF_CYAN     0x07FF 
#define CF_LIME     0x07E0
#define TFT_BROWN   0x9A60

// ============ UI HELPERS ============

void drawIcons() {
    tft.fillCircle(20, 75, 3, CF_ORANGE);
    tft.fillRect(19, 68, 3, 8, CF_ORANGE);
    tft.fillTriangle(140, 68, 135, 75, 145, 75, CF_CYAN);
    tft.fillCircle(140, 75, 3, CF_CYAN);
    tft.drawCircle(20, 205, 5, TFT_YELLOW);
    tft.drawLine(20, 205, 23, 202, TFT_YELLOW);
    tft.fillTriangle(140, 200, 135, 207, 145, 207, CF_LIME);
    tft.fillRect(139, 207, 2, 3, TFT_BROWN);
}

void showLoading(String msg, int percent) {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawCentreString(msg, 120, 140, 2);
    tft.drawRoundRect(40, 170, 160, 15, 4, TFT_DARKCYAN);
    uint16_t barCol = (percent < 40) ? TFT_RED : (percent < 80) ? TFT_YELLOW : CF_CYAN;
    tft.fillRect(42, 172, map(percent, 0, 100, 0, 156), 11, barCol);
}

// ============ UI PAGES ============

void drawStaticDashboard() {
    tft.fillScreen(TFT_BLACK);
    tft.fillRect(0, 0, 240, 45, CF_NAVY);
    tft.drawFastHLine(0, 45, 240, TFT_DARKCYAN); 
    tft.setTextColor(TFT_WHITE);
    tft.drawCentreString("METRO-METRICS", 120, 15, 2); 

    tft.drawFastVLine(120, 55, 240, CF_DARKGREY);
    tft.drawFastHLine(10, 175, 220, CF_DARKGREY);

    tft.setTextColor(TFT_WHITE);
    tft.drawString("TEMP", 30, 60, 2);
    tft.drawString("HUMIDITY", 150, 60, 2);
    tft.drawString("BARO", 30, 190, 2);
    tft.drawString("SOIL", 150, 190, 2);

    tft.setTextColor(TFT_LIGHTGREY);
    tft.drawString("FEELS:", 30, 128, 2);
    tft.drawString("ALT:", 30, 255, 2);
    drawIcons();
}

void updateDashboardValues() {
    if (currentPage != DASHBOARD) return;
    tft.setTextPadding(100);

    tft.setTextColor(CF_ORANGE, TFT_BLACK);
    tft.drawCentreString(isnan(temp) ? "--.-C" : String(temp, 1) + "C", 60, 85, 4); 
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(String(hi, 1) + "C", 80, 128, 2);

    tft.setTextColor(CF_CYAN, TFT_BLACK);
    tft.drawCentreString(isnan(hum) ? "--%" : String(hum, 0) + "% RH", 180, 85, 4); 

    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawCentreString(String(pres, 0) + "hPa", 60, 215, 4); 
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(String(alt, 0) + "m", 70, 255, 2);

    tft.setTextColor(CF_LIME, TFT_BLACK);
    tft.drawCentreString(String(soil, 0) + "%", 180, 215, 4); 
    
    String sStat = (soil < 30) ? "DRY" : (soil < 70) ? "MOIST" : "WET";
    uint16_t sCol = (soil < 30) ? CF_ORANGE : (soil < 70) ? CF_LIME : CF_CYAN;
    tft.setTextColor(sCol, TFT_BLACK);
    tft.drawCentreString("[" + sStat + "]", 180, 245, 2);

    uint16_t dotCol = client.connected() ? CF_LIME : TFT_RED;
    tft.fillCircle(220, 22, 5, dotCol);
}

void drawInsights() {
    tft.fillScreen(TFT_BLACK);
    tft.fillRect(0, 0, 240, 45, CF_NAVY);
    tft.drawCentreString("ADVISORY", 120, 12, 4);
    tft.setTextSize(2);
    tft.setCursor(15, 70);
    tft.setTextColor(CF_ORANGE); tft.println("HEAT INDEX:");
    tft.setTextColor(TFT_WHITE);
    tft.println((temp > 30) ? " Drink water." : " Normal.");
    tft.setCursor(15, 160);
    tft.setTextColor(CF_LIME); tft.println("SOIL STATE:");
    tft.setTextColor(TFT_WHITE);
    tft.println((soil < 35) ? " Needs water." : " Healthy.");
    tft.setTextSize(1);
}

void drawSystemPage() {
    tft.fillScreen(TFT_BLACK);
    tft.fillRect(0, 0, 240, 45, CF_NAVY);
    tft.drawCentreString("SYSTEM", 120, 12, 4);
    tft.setTextSize(2);
    tft.setCursor(15, 80); tft.setTextColor(TFT_YELLOW); tft.print("IP: ");
    tft.setTextColor(TFT_WHITE); tft.println(WiFi.localIP().toString());
    tft.setCursor(15, 150); tft.setTextColor(TFT_MAGENTA); tft.print("MQTT: ");
    tft.println(client.connected() ? "ONLINE" : "OFFLINE");
    tft.setTextSize(1);
}

// ============ NEW: MQTT PUBLISH HELPER ============
void publishData() {
    StaticJsonDocument<256> doc;
    doc["temperature"] = temp;
    doc["humidity"] = hum;
    doc["pressure"] = pres;
    doc["altitude"] = alt;
    doc["heatIndex"] = hi;
    doc["soilMoisture"] = soil;

    char buffer[256];
    serializeJson(doc, buffer);
    
    if (client.connected()) {
        client.publish("weather/station/data", buffer);
        Serial.print("MQTT Sent: ");
        Serial.println(buffer);
    } else {
        Serial.println("MQTT Not Connected, skipping publish...");
    }
}

// ============ MAIN SETUP ============
void setup() {
    Serial.begin(115200);
    pinMode(BTN_NEXT, INPUT_PULLUP);
    pinMode(BTN_PREV, INPUT_PULLUP);
    
    tft.init();
    tft.setRotation(0);
    tft.fillScreen(TFT_BLACK);
    
    showLoading("BOOTING SENSORS", 20);
    dht.begin(); 
    if (!bmp280.begin(0x76)) bmp280.begin(0x77); 
    
    bmp280.setSampling(Adafruit_BMP280::MODE_NORMAL, 
                  Adafruit_BMP280::SAMPLING_X2, 
                  Adafruit_BMP280::SAMPLING_X16, 
                  Adafruit_BMP280::FILTER_X16, 
                  Adafruit_BMP280::STANDBY_MS_500);

    showLoading("SEARCHING WIFI", 55);
    WiFi.begin(ssid, password);
    int retry = 0;
    while (WiFi.status() != WL_CONNECTED && retry < 60) { delay(100); retry++; }
    
    showLoading("CONNECTING MQTT", 85);
    client.setServer(mqtt_server, 1883);
    
    showLoading("READY", 100);
    delay(500);
    drawStaticDashboard();
}

// ============ MAIN LOOP ============
void loop() {
    // 1. Maintain MQTT Connection
    if (!client.connected() && millis() - lastMqttRetry > 5000) {
        lastMqttRetry = millis();
        if (client.connect("ESP32_METRO")) {
            Serial.println("✓ MQTT Connected");
        }
    } else { 
        client.loop(); 
    }

    // 2. Handle Buttons
    if (millis() - lastBtnPress > 350) { 
        bool next = digitalRead(BTN_NEXT) == LOW;
        bool prev = digitalRead(BTN_PREV) == LOW;
        if (next || prev) {
            currentPage = next ? (PageState)((currentPage + 1) % 3) : (PageState)((currentPage - 1 + 3) % 3);
            pageChanged = true;
            lastBtnPress = millis();
        }
    }

    // 3. Read Sensors and Publish
    if (millis() - lastSensorRead > 2000) {
        lastSensorRead = millis();
        temp = dht.readTemperature();
        hum = dht.readHumidity();
        pres = bmp280.readPressure() / 100.0F;
        alt = bmp280.readAltitude(localSeaLevelPressure);
        
        int rawSoil = analogRead(SOIL_PIN);
        soil = map(rawSoil, soilDry, soilWet, 0, 100);
        soil = constrain(soil, 0, 100); 
        
        hi = dht.computeHeatIndex(temp, hum, false);
        
        // --- SEND DATA VIA MQTT ---
        publishData(); 
        
        if (currentPage == DASHBOARD && !pageChanged) updateDashboardValues();
    }

    // 4. Update UI
    if (pageChanged) {
        if (currentPage == DASHBOARD) { drawStaticDashboard(); updateDashboardValues(); } 
        else if (currentPage == INSIGHTS) drawInsights();
        else if (currentPage == SYSTEM) drawSystemPage();
        pageChanged = false;
    }
}