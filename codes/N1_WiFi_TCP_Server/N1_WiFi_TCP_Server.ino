#include <WiFi.h>

// Wi-Fi hotspot credentials
const char* ssid = "Mine_Localization";
const char* password = "MineWorker123";

// TCP server on port 5000
WiFiServer server(5000);

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println(" UNDERGROUND MINE LOCALIZATION");
  Serial.println(" FIXED NODE N1");
  Serial.println("================================");

  // Configure ESP32 as Wi-Fi Access Point
  WiFi.mode(WIFI_AP);

  // Start Wi-Fi hotspot
  bool success = WiFi.softAP(ssid, password);

  if (success) {

    Serial.println("Wi-Fi Hotspot Started");

    Serial.print("Network Name: ");
    Serial.println(ssid);

    Serial.print("N1 IP Address: ");
    Serial.println(WiFi.softAPIP());

  } else {

    Serial.println("Wi-Fi Hotspot Failed");
    return;
  }

  // Start TCP server
  server.begin();

  Serial.println();
  Serial.println("TCP Server Started");
  Serial.println("Listening on Port: 5000");

  Serial.println();
  Serial.println("Waiting for ESP32 N3...");
}

void loop() {

  // Check for incoming TCP connection
  WiFiClient client = server.available();

  if (client) {

    Serial.println();
    Serial.println("================================");
    Serial.println("NEW DEVICE CONNECTED");
    Serial.println("================================");

    Serial.print("Client IP: ");
    Serial.println(client.remoteIP());

    // Receive messages
    while (client.connected()) {

      if (client.available()) {

        String message = client.readStringUntil('\n');

        message.trim();

        if (message.length() > 0) {

          Serial.println();
          Serial.println("MESSAGE RECEIVED");
          Serial.println("-------------------------------");

          Serial.println(message);

          Serial.println("-------------------------------");
        }
      }

      delay(1);
    }

    client.stop();

    Serial.println("Client Disconnected");
  }

}