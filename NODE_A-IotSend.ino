#include <esp_now.h>
#include <WiFi.h>
#include <DHT.h>

// --- CONFIGURATION ---
#define DHTPIN 4      // Digital pin connected to the DHT sensor
#define DHTTYPE DHT22 // DHT 22 (AM2302)
#define SOIL_PIN 34   // Analog pin for Soil Moisture
#define LIGHT_PIN 35  // Analog pin for Light Sensor
#define SLEEP_TIME_US 600 * 1000000 // 10 Minutes in Microseconds

// --- MAC ADDRESS OF NODE B ---
// REPLACE WITH THE ACTUAL MAC ADDRESS OF NODE B
uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; 

// --- DATA STRUCTURE ---
// MUST match Node B structure perfectly. 
// 'packed' attribute prevents memory alignment bugs.
typedef struct struct_message {
  float temp;
  float hum;
  int light;
  int soil;
  int readingId;
} __attribute__((packed)) struct_message;

struct_message myData;
DHT dht(DHTPIN, DHTTYPE);
esp_now_peer_info_t peerInfo;

// Callback when data is sent
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("\r\nLast Packet Send Status:\t");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}

void setup() {
  Serial.begin(115200);
  
  // Init Sensors
  dht.begin();
  pinMode(SOIL_PIN, INPUT);
  pinMode(LIGHT_PIN, INPUT);

  // Init WiFi (Station Mode)
  WiFi.mode(WIFI_STA);

  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Register Send Callback
  esp_now_register_send_cb(OnDataSent);

  // Register Peer
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }

  // --- READ SENSORS ---
  myData.temp = dht.readTemperature();
  myData.hum = dht.readHumidity();
  myData.light = analogRead(LIGHT_PIN); // 0-4095
  myData.soil = analogRead(SOIL_PIN);   // 0-4095
  myData.readingId = random(1, 1000);   // Simple ID to track packets

  // Check if read failed
  if (isnan(myData.temp) || isnan(myData.hum)) {
    Serial.println("Failed to read from DHT sensor!");
    myData.temp = 0.0;
    myData.hum = 0.0;
  }

  // --- SEND DATA ---
  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));

  if (result == ESP_OK) {
    Serial.println("Sent with success");
  } else {
    Serial.println("Error sending the data");
  }

  // --- DEEP SLEEP ---
  // Sleep to save battery. Remove this block if you want continuous power.
  Serial.println("Going to sleep now");
  Serial.flush(); 
  esp_sleep_enable_timer_wakeup(SLEEP_TIME_US);
  esp_deep_sleep_start();
}

void loop() {
  // Loop is empty because we use Deep Sleep in setup()
}
