#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32  
#define OLED_RESET -1 

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

const char* ssid = "TendaSALA"; 
const char* password = "LopezAguirre018"; 
const char* serverName = "https://dintel-backend.onrender.com/f1/dashboard/11";

unsigned long lastRequest = 0;
const unsigned long interval = 15000;

// --- VARIABLES PARA EL COUNTDOWN LOCAL ---
long secondsLeft = 0;
unsigned long lastSecondUpdate = 0;
String currentMode = "IDLE";
String currentGP, currentVal, currentMsg, currentDriver;

void setup() {
  Serial.begin(115200);
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) for(;;);
  
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(2); 
  display.setCursor(22, 8); 
  display.print("D N T L");
  display.display();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
}

void loop() {
  // 1. PETICIÓN AL SERVIDOR (Cada 15 segundos)
  if (WiFi.status() == WL_CONNECTED && (millis() - lastRequest > interval || lastRequest == 0)) {
    WiFiClientSecure *client = new WiFiClientSecure;
    if(client) {
      client->setInsecure(); 
      HTTPClient http;
      if (http.begin(*client, serverName)) {
        int httpResponseCode = http.GET();
        if (httpResponseCode > 0) {
          String payload = http.getString();
          StaticJsonDocument<1024> doc;
          deserializeJson(doc, payload);

          currentMode   = doc["mode"].as<String>();
          currentGP     = doc["gp"].as<String>();
          currentVal    = doc["val"].as<String>();
          currentMsg    = doc["msg"].as<String>();
          currentDriver = doc["driver"].as<String>();

          if (currentMode == "COUNT") {
            secondsLeft = currentVal.toInt();
            lastSecondUpdate = millis();
          }
        }
        http.end();
      }
      delete client;
    }
    lastRequest = millis();
  }

  // 2. ACTUALIZACIÓN DEL CONTEO (Cada 1 segundo)
  if (currentMode == "COUNT" && secondsLeft > 0) {
    if (millis() - lastSecondUpdate >= 1000) {
      secondsLeft--;
      lastSecondUpdate = millis();
      drawDisplay(); // Redibuja solo si es countdown para ver el segundero
    }
  } else {
    // Para otros modos, dibuja normalmente según el ciclo del loop
    drawDisplay();
  }
}

void drawDisplay() {
  display.clearDisplay();
  display.setTextColor(WHITE);

  if (currentMode == "NEXT" || currentMode == "COUNT") {
    // --- MITAD IZQUIERDA: Piloto ---
    display.setTextSize(2);
    display.setCursor(2, 10); 
    display.print(currentDriver);

    // --- MITAD DERECHA: Tiempo / Countdown ---
    display.setTextSize(1);
    display.setCursor(75, 4);

    if (currentMode == "COUNT") {
      // Formato MM:SS
      int m = secondsLeft / 60;
      int s = secondsLeft % 60;
      if (m < 10) display.print("0");
      display.print(m);
      display.print(":");
      if (s < 10) display.print("0");
      display.print(s);
    } else {
      display.print(currentVal); // "0D 14H"
    }

    display.setCursor(75, 20);
    display.print(currentGP);
  } 
  else if (currentMode == "LIVE" || currentMode == "POST") {
    display.setTextSize(3);
    display.setCursor(0, 4);
    display.print(currentVal);
    
    display.setTextSize(1);
    display.setCursor(75, 4);  display.print(currentGP);
    display.setCursor(75, 20); display.print(currentMsg);
  }
  else if (currentMode == "LEGACY") {
    display.setTextSize(2);
    display.setCursor(0, 0);   display.print(currentVal);
    display.setTextSize(1);
    display.setCursor(0, 20);  display.print(currentGP + " " + currentMsg);
  }
  else { 
    display.setTextSize(2);
    display.setCursor(22, 8);
    display.print("D N T L");
  }

  display.display();
}