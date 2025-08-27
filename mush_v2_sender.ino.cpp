#line 1 "C:\\Users\\Paras Gupta\\OneDrive\\Documents\\Arduino\\mush_v2_sender\\mush_v2_sender.ino"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include "DFRobot_ENS160.h"
#include "DFRobot_SHT20.h"

// ENS160 and SHT20 setup
DFRobot_ENS160_I2C ens160(&Wire, 0x53);
DFRobot_SHT20 sht20(&Wire);

#define SDA_PIN 8
#define SCL_PIN 9

// Structure to send data
typedef struct struct_message {
  uint16_t tvoc;
  uint16_t eco2;
  float temperature;
  float humidity;
} struct_message;

struct_message myData;

// Receiver MAC address
uint8_t receiverMAC[] = {0xE4, 0xB0, 0x63, 0xB9, 0x1D, 0x74};

// ESP-NOW send callback
#line 29 "C:\\Users\\Paras Gupta\\OneDrive\\Documents\\Arduino\\mush_v2_sender\\mush_v2_sender.ino"
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status);
#line 34 "C:\\Users\\Paras Gupta\\OneDrive\\Documents\\Arduino\\mush_v2_sender\\mush_v2_sender.ino"
void setup();
#line 72 "C:\\Users\\Paras Gupta\\OneDrive\\Documents\\Arduino\\mush_v2_sender\\mush_v2_sender.ino"
void loop();
#line 29 "C:\\Users\\Paras Gupta\\OneDrive\\Documents\\Arduino\\mush_v2_sender\\mush_v2_sender.ino"
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  // ENS160 init
  if (ens160.begin() != NO_ERR) {
    Serial.println("ENS160 not found!");
    while (1);
  }
  ens160.setPWRMode(ENS160_STANDARD_MODE);


  // SHT20 init
  sht20.initSHT20();
  delay(100);
  sht20.checkSHT20();

  // Wi-Fi + ESP-NOW init
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed!");
    return;
  }
  esp_now_register_send_cb(OnDataSent);

  // Add receiver peer
  esp_now_peer_info_t peerInfo;
  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  if (!esp_now_is_peer_exist(receiverMAC)) {
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
      Serial.println("Failed to add peer");
      return;
    }
  }
}

void loop() {
  myData.tvoc = ens160.getTVOC();
  myData.eco2 = ens160.getECO2();
  myData.temperature = sht20.readTemperature();
  myData.humidity = sht20.readHumidity();

  // Send data
  esp_now_send(receiverMAC, (uint8_t *)&myData, sizeof(myData));

  Serial.print("TVOC: "); Serial.print(myData.tvoc);
  Serial.print(" ppb | eCO2: "); Serial.print(myData.eco2);
  Serial.print(" ppm | Temp: "); Serial.print(myData.temperature);
  Serial.print(" °C | Humidity: "); Serial.print(myData.humidity);
  Serial.println(" %");

  delay(2000);
}

