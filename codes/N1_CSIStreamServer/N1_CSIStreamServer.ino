
#include <WiFi.h>

const char* ssid = "Mine_Localization";
const char* password = "MineWorker123";

const uint16_t TCP_PORT = 5000;
const uint32_t SEND_INTERVAL_MS = 100;

WiFiServer server(TCP_PORT);
WiFiClient workerClient;

uint32_t lastSend = 0;
uint32_t sequenceNumber = 0;

void setup() {
    Serial.begin(115200);
    delay(1000);

    WiFi.mode(WIFI_AP);

    if (!WiFi.softAP(ssid, password, 1)) {
        Serial.println("ERROR: N1 AP failed");
        while (true) delay(1000);
    }

    server.begin();
    server.setNoDelay(true);

    Serial.println();
    Serial.println("================================");
    Serial.println(" N1 CSI STREAM SERVER");
    Serial.println("================================");

    Serial.print("SSID: ");
    Serial.println(ssid);

    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());

    Serial.print("AP MAC: ");
    Serial.println(WiFi.softAPmacAddress());

    Serial.println("TCP Port: 5000");
    Serial.println("WiFi Channel: 1");
    Serial.println("Waiting for N3 connection...");
}

void loop() {

    // Accept N3 connection
    if (!workerClient || !workerClient.connected()) {

        if (workerClient) {
            workerClient.stop();
        }

        WiFiClient incoming = server.available();

        if (incoming) {
            workerClient = incoming;
            workerClient.setNoDelay(true);

            lastSend = millis();

            Serial.println();
            Serial.println("N3 TCP CONNECTED");

            Serial.print("Client IP: ");
            Serial.println(workerClient.remoteIP());
        }
    }

    // Send periodic Wi-Fi packets to N3
    if (workerClient && workerClient.connected()) {

        while (workerClient.available()) {
            workerClient.read();
        }

        uint32_t now = millis();

        if ((uint32_t)(now - lastSend) >= SEND_INTERVAL_MS) {

            lastSend = now;

            char packet[96];

            int length = snprintf(
                packet,
                sizeof(packet),
                "N1_CSI_PROBE,%lu,%lu\n",
                (unsigned long)sequenceNumber,
                (unsigned long)now
            );

            if (length > 0) {

                size_t sent = workerClient.write(
                    (const uint8_t*)packet,
                    (size_t)length
                );

                if (sent == (size_t)length) {
                    sequenceNumber++;
                } else {
                    Serial.println("TCP SEND FAILED");
                    workerClient.stop();
                }
            }
        }
    }

    // Status every five seconds
    static uint32_t lastStatus = 0;

    if (millis() - lastStatus >= 5000) {

        lastStatus = millis();

        Serial.printf(
            "N1 STATUS | TCP: %s | Probes: %lu | Stations: %d\n",
            (workerClient && workerClient.connected()) ? "CONNECTED" : "WAITING",
            (unsigned long)sequenceNumber,
            WiFi.softAPgetStationNum()
        );
    }

    delay(1);
}
