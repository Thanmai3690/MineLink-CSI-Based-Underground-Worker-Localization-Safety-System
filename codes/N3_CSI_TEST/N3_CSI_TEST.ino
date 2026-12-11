#include <WiFi.h>
#include <esp_wifi.h>

// ==================================================
// WIFI CONFIGURATION
// ==================================================

const char* ssid = "Mine_Localization";
const char* password = "MineWorker123";


// ==================================================
// DEVICE CONFIGURATION
// ==================================================

const char* WORKER_ID = "W001";
const char* RECEIVER_ID = "N3";
const char* NETWORK_ID = "N1_AP";


// ==================================================
// CSI CONFIGURATION
// ==================================================

#define MAX_CSI_LENGTH 384

wifi_csi_config_t csiConfig = {};


// ==================================================
// CSI VARIABLES
// ==================================================

volatile uint32_t csiPacketCount = 0;

volatile int latestRSSI = 0;
volatile int latestCSILength = 0;
volatile int latestSampleCount = 0;

int8_t latestCSI[MAX_CSI_LENGTH] = {0};

portMUX_TYPE csiMux = portMUX_INITIALIZER_UNLOCKED;


// ==================================================
// CSI RECEIVE CALLBACK
// ESP32 ARDUINO CORE 3.3.11
// ==================================================

void csiCallback(void* ctx, wifi_csi_info_t* info) {

    if (info == nullptr || info->buf == nullptr) {
        return;
    }

    portENTER_CRITICAL(&csiMux);

    // Increment packet counter
    csiPacketCount++;

    // Store RSSI
    latestRSSI = info->rx_ctrl.rssi;

    // Store original CSI length
    latestCSILength = info->len;

    // Prevent buffer overflow
    int copyLength = (info->len < MAX_CSI_LENGTH)
                     ? (int)info->len
                     : MAX_CSI_LENGTH;

    // Copy complete available CSI data
    for (int i = 0; i < copyLength; i++) {

        latestCSI[i] = info->buf[i];

    }

    latestSampleCount = copyLength;

    portEXIT_CRITICAL(&csiMux);
}


// ==================================================
// CONNECT TO N1 WIFI HOTSPOT
// ==================================================

void connectToWiFi() {

    WiFi.mode(WIFI_STA);

    WiFi.setSleep(false);

    WiFi.begin(ssid, password);

    Serial.println();
    Serial.print("Connecting to N1 Wi-Fi");

    while (WiFi.status() != WL_CONNECTED) {

        delay(500);

        Serial.print(".");
    }

    Serial.println();

    Serial.println("Wi-Fi connected successfully");

    Serial.print("N3 IP Address: ");
    Serial.println(WiFi.localIP());

    Serial.print("N3 MAC Address: ");
    Serial.println(WiFi.macAddress());

    Serial.print("Wi-Fi Channel: ");
    Serial.println(WiFi.channel());

    // Disable Wi-Fi power saving
    esp_wifi_set_ps(WIFI_PS_NONE);
}


// ==================================================
// INITIALIZE CSI
// ==================================================

bool initializeCSI() {

    Serial.println();
    Serial.println("Initializing CSI...");

    // Configure CSI
    csiConfig.lltf_en = true;

    csiConfig.htltf_en = true;

    csiConfig.stbc_htltf2_en = true;

    csiConfig.ltf_merge_en = true;

    csiConfig.channel_filter_en = false;

    csiConfig.manu_scale = false;

    csiConfig.shift = 0;


    // Register CSI callback
    esp_err_t callbackResult =
        esp_wifi_set_csi_rx_cb(csiCallback, nullptr);

    if (callbackResult != ESP_OK) {

        Serial.printf(
            "CSI callback registration failed: %s\n",
            esp_err_to_name(callbackResult)
        );

        return false;
    }

    Serial.println("CSI callback registered");


    // Apply CSI configuration
    esp_err_t configResult =
        esp_wifi_set_csi_config(&csiConfig);

    if (configResult != ESP_OK) {

        Serial.printf(
            "CSI configuration failed: %s\n",
            esp_err_to_name(configResult)
        );

        return false;
    }

    Serial.println("CSI configuration successful");


    // Enable CSI collection
    esp_err_t enableResult =
        esp_wifi_set_csi(true);

    if (enableResult != ESP_OK) {

        Serial.printf(
            "CSI enable failed: %s\n",
            esp_err_to_name(enableResult)
        );

        return false;
    }

    Serial.println("CSI ENABLED SUCCESSFULLY");

    return true;
}


// ==================================================
// PRINT CSV HEADER
// ==================================================

void printCSVHeader() {

    Serial.println(
        "timestamp_ms,worker_id,receiver_id,network_id,"
        "packet_no,rssi_dbm,csi_length,csi_bytes_copied,csi_data"
    );
}


// ==================================================
// PRINT CSV RECORD
// ==================================================

void printCSVRecord(
    uint32_t timestamp,
    uint32_t packetNumber,
    int rssi,
    int csiLength,
    int sampleCount,
    int8_t samples[]
) {

    // Print fixed CSV columns
    Serial.print(timestamp);
    Serial.print(",");

    Serial.print(WORKER_ID);
    Serial.print(",");

    Serial.print(RECEIVER_ID);
    Serial.print(",");

    Serial.print(NETWORK_ID);
    Serial.print(",");

    Serial.print(packetNumber);
    Serial.print(",");

    Serial.print(rssi);
    Serial.print(",");

    Serial.print(csiLength);
    Serial.print(",");

    Serial.print(sampleCount);
    Serial.print(",");


    // Print CSI values as a quoted CSV field
    Serial.print("\"");

    for (int i = 0; i < sampleCount; i++) {

        Serial.print(samples[i]);

        if (i < sampleCount - 1) {
            Serial.print(",");
        }
    }

    Serial.println("\"");
}


// ==================================================
// SETUP
// ==================================================

void setup() {

    Serial.begin(115200);

    delay(1500);

    Serial.println();

    Serial.println("========================================");

    Serial.println("   UNDERGROUND MINE LOCALIZATION");

    Serial.println("       N3 CSV DATA COLLECTION");

    Serial.println("========================================");


    // Connect N3 to N1
    connectToWiFi();


    // Initialize CSI
    if (!initializeCSI()) {

        Serial.println();
        Serial.println("CSI INITIALIZATION FAILED");

        while (true) {
            delay(1000);
        }
    }


    Serial.println();

    Serial.println("CSI COLLECTION READY");

    Serial.println("Waiting for incoming Wi-Fi packets...");

    Serial.println();

    // Start CSV output
    printCSVHeader();
}


// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

    static uint32_t lastPrintedPacketCount = 0;

    uint32_t packets;

    int rssi;

    int csiLength;

    int sampleCount;

    int8_t samples[MAX_CSI_LENGTH] = {0};


    // Safely copy the latest CSI measurement
    portENTER_CRITICAL(&csiMux);

    packets = csiPacketCount;

    rssi = latestRSSI;

    csiLength = latestCSILength;

    sampleCount = latestSampleCount;

    for (int i = 0; i < sampleCount; i++) {

        samples[i] = latestCSI[i];

    }

    portEXIT_CRITICAL(&csiMux);


    // Print only when a new CSI packet is available
    if (packets > lastPrintedPacketCount) {

        lastPrintedPacketCount = packets;

        printCSVRecord(
            millis(),
            packets,
            rssi,
            csiLength,
            sampleCount,
            samples
        );
    }

    delay(10);
}