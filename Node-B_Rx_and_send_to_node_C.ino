#include <esp_now.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- OLED CONFIGURATION ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- SERIAL 2 PINS (To Node C) ---
#define RXD2 16
#define TXD2 17

// --- DATA STRUCTURE ---
// MUST match Node A
typedef struct struct_message {
  float temp;
  float hum;
  int light;
  int soil;
  int readingId;
} __attribute__((packed)) struct_message;

struct_message myData;

// --- CALLBACK: DATA RECEIVED ---
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  memcpy(&myData, incomingData, sizeof(myData));
  
  // 1. DISPLAY ON OLED
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("Temp: "); display.print(myData.temp); display.println(" C");
  display.print("Hum:  "); display.print(myData.hum); display.println(" %");
  display.print("Light:"); display.println(myData.light);
  display.print("Soil: "); display.println(myData.soil);
  display.display();

  // 2. SEND TO NODE C (CLEAN DATA ONLY)
  // Format: <temp,hum,light,soil>
  // The < > brackets are critical for Node C's robust parser
  Serial2.printf("<%.2f,%.2f,%d,%d>\n", myData.temp, myData.hum, myData.light, myData.soil);

  // 3. DEBUG TO COMPUTER (USB)
  Serial.print("Received ID: ");
  Serial.println(myData.readingId);
}

void setup() {
  // Init Serial for Debugging (USB)
  Serial.begin(115200);
  
  // Init Serial for Node C communication
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);

  // Init OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("Node B Ready...");
  display.display();

  // Init WiFi
  WiFi.mode(WIFI_STA);

  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Register Receive Callback
  esp_now_register_recv_cb(OnDataRecv);
}

void loop() {
  // Nothing to do here, everything happens in OnDataRecv
  delay(1000); 
}
