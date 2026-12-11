#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_mac.h>

// Existing Wi-Fi network
const char* ssid = "Mine_Localization";
const char* password = "MineWorker123";

// N3 wearable MAC address
uint8_t n3Address[] = {
  0x20, 0x9B, 0xA9, 0x61, 0xDB, 0x18
};

// Packet structure
typedef struct {
  uint32_t sequence;
  uint32_t uptime;
  char anchorID[4];
} MeasurementPacket;

MeasurementPacket packet;

unsigned long previousMillis = 0;

const unsigned long interval = 500;

void connectToWiFi() {

  WiFi.mode(WIFI_STA);

  WiFi.begin(ssid, password);

  Serial.print("Connecting to N1 Wi-Fi Hotspot");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("N2 connected successfully");

  Serial.print("N2 IP Address: ");
  Serial.println(WiFi.localIP());

  Serial.print("Wi-Fi Channel: ");
  Serial.println(WiFi.channel());

  Serial.print("N2 MAC Address: ");
  Serial.println(WiFi.macAddress());

  uint8_t softAPMAC[6];

  esp_read_mac(softAPMAC, ESP_MAC_WIFI_SOFTAP);

  Serial.print("N2 SoftAP MAC Address: ");

  for (int i = 0; i < 6; i++) {
      if (softAPMAC[i] < 16) {
          Serial.print("0");
    }
    Serial.print(softAPMAC[i], HEX);
    if (i < 5) {
        Serial.print(":");
    }
  }

  Serial.println();
}

void initializeESPNow() {

  if (esp_now_init() != ESP_OK) {

    Serial.println("ESP-NOW initialization failed");
    return;
  }

  Serial.println("ESP-NOW initialized successfully");

  esp_now_peer_info_t peerInfo = {};

  memcpy(peerInfo.peer_addr, n3Address, 6);

  peerInfo.channel = WiFi.channel();

  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) == ESP_OK) {

    Serial.println("N3 added as ESP-NOW peer");

  } else {

    Serial.println("Failed to add N3 peer");
  }
}

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("==================================");
  Serial.println("UNDERGROUND MINE LOCALIZATION");
  Serial.println("N2 ESP-NOW TRANSMITTER");
  Serial.println("==================================");

  connectToWiFi();

  initializeESPNow();

  strcpy(packet.anchorID, "N2");

  packet.sequence = 0;

  Serial.println();
  Serial.println("N2 is ready to transmit packets");
}

void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected");
    delay(1000);
    return;
  }

  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {

    previousMillis = currentMillis;

    packet.sequence++;

    packet.uptime = millis();

    esp_err_t result = esp_now_send(
      n3Address,
      (uint8_t*)&packet,
      sizeof(packet)
    );

    if (result == ESP_OK) {

      Serial.print("Packet transmitted | Anchor: ");
      Serial.print(packet.anchorID);

      Serial.print(" | Sequence: ");
      Serial.println(packet.sequence);

    } else {

      Serial.print("Transmission failed. Error: ");
      Serial.println(result);
    }
  }
}