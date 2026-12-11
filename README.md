# MineLink: Modular CSI-Based Wi-Fi Infrastructure for Underground Communication, Worker Localization & Smart Mine Safety

A low-cost, modular IoT prototype built on **ESP32-WROOM-32** microcontrollers and machine learning to classify worker positions and monitor emergency alerts in GPS-denied underground environments using Wi-Fi **Channel State Information (CSI)** and **Received Signal Strength Indicator (RSSI)**.
---

## 📌 Overview

Satellite navigation (GNSS/GPS) cannot penetrate underground rock formations, making worker tracking during emergencies such as rockfalls or gas leaks difficult. **MineLink** investigates Wi-Fi CSI and RSSI fingerprinting on off-the-shelf ESP32 hardware as an accessible alternative to expensive UWB or specialized Intel 5300 NIC setups.

### Key Capabilities
* **Discrete Zone Localization:** Classifies a wearable worker node across **15 predefined spatial grid locations** inside a controlled $5.0\text{ m} \times 0.86\text{ m}$ testbed using extracted CSI subcarrier amplitudes and RSSI.
* **Emergency SOS & Status Telemetry:** Real-time `SAFE` / `SOS` status transmission from the wearable node (`W01`) with local LED and buzzer alerts upon emergency button activation.
* **Modular Anchor Architecture:** Combines a Wi-Fi SoftAP base station (`N1`), an ESP-NOW secondary anchor (`N2`), and a mobile wearable node (`N3`).

---

## 🏗️ System Architecture

| Node | Hardware | Coordinates $(x, y)$ | Role & Status |
| :--- | :--- | :--- | :--- |
| **N1 (Base Anchor)** | ESP32-WROOM-32 | `(0, 0)` | Hosts Wi-Fi SoftAP (`Mine_Localization`), TCP server (Port `5000`), and serves as the primary CSI/RSSI link. |
| **N2 (Secondary Anchor)** | ESP32-WROOM-32 | `(5.0, 0.86)` | Fixed reference anchor; ESP-NOW peer communication and worker status reception tested (dual-anchor CSI fusion planned for future work). |
| **N3 (Wearable Node)** | ESP32-WROOM-32 | Mobile (`P1`–`P15`) | Worker unit equipped with an SOS push button, LED, and buzzer; streams CSI/RSSI packets and worker status (`W01`). |
| **Workstation** | Laptop (Python) | — | Handles serial/wireless data logging, preprocessing, feature extraction, ML training, and evaluation. |

---

## 🧪 Experimental Setup & Dataset

* **Testbed Dimensions:** Controlled $5.0\text{ m} \times 0.86\text{ m}$ indoor corridor (diagonal $\approx 5.07\text{ m}$).
* **Grid Layout:** 15 measurement points (`P1`–`P15`) arranged across $x \in \{0.5, 1.5, 2.5, 3.5, 4.5\}\text{ m}$ and $y \in \{0.15, 0.43, 0.73\}\text{ m}$.
* **Dataset Size:**
  * **Raw Records:** 4,454 packets
  * **Excluded / Noisy Records:** 134 packets
  * **Cleaned Dataset:** 4,320 labeled records (192 CSI features + 1 RSSI feature per record)

---

## 📊 Machine Learning Results

### 1. Classifier Comparison (Top-20 CSI Features + RSSI)
Evaluated on an 80/20 stratified split (864 test records):

| Model | Configuration | Accuracy | Macro Precision | Macro Recall | Macro F1 |
| :--- | :--- | :---: | :---: | :---: | :---: |
| **KNN** | $k=5$, distance-weighted, Euclidean, `StandardScaler` | 85.19% | 85.40% | 85.33% | 85.27% |
| **Random Forest** | 200 trees, `random_state=42` | 85.65% | 85.87% | 85.87% | 85.68% |
| **SVM (Best)** | RBF kernel, $C=10$, `gamma='scale'`, `StandardScaler` | **88.31%** | **88.57%** | **88.50%** | **88.40%** |

### 2. Effect of CSI Feature Count (RBF SVM)

| Feature Subset | Accuracy | Macro F1 |
| :--- | :---: | :---: |
| Top 20 CSI + RSSI | 88.31% | 88.40% |
| Top 40 CSI + RSSI | 91.90% | 91.97% |
| **All 192 CSI + RSSI** | **97.57%** | **97.56%** |

### 3. Spatial Localization Error (All-192 SVM Evaluation)
Evaluated across 870 test records (`850 / 870` exact grid matches = **97.70% grid accuracy**):
* **Median Error:** `0.0000 m` (exact class match)
* **Mean Localization Error:** `0.0457 m`
* **RMSE:** `0.3471 m`
* **Max Error:** `4.0098 m`
* **Predictions Within 0.5 m / 1.0 m:** `853 / 870` (98.05%)

---

## ⚠️ Scope & Known Limitations

* **Controlled Environment Only:** Experiments were conducted in an indoor room rather than an active underground mine; multipath characteristics in actual tunnels will differ.
* **Discrete Classification:** The model classifies among 15 trained grid coordinates rather than continuous $(x, y)$ regression.
* **Single-Path CSI:** Current CSI/RSSI localization uses the `N1–N3` link; `N2` dual-anchor CSI integration and cross-session validation are part of future work.

---

## 🛠️ Tech Stack

* **Hardware:** ESP32-WROOM-32 (x3), Push Button, LED, Active Buzzer
* **Firmware & Protocols:** Arduino / ESP-IDF Wi-Fi CSI API, 802.11 b/g/n SoftAP, TCP Sockets, ESP-NOW
* **Machine Learning & Analysis:** Python, `scikit-learn` (SVC, RandomForestClassifier, KNeighborsClassifier, StandardScaler), `NumPy`, `Pandas`, `Matplotlib`

---

## 👥 Authors & Guidance

* **Team:** N. Thanmai Sree, P. Rishitha, B. Chenchu Lakshmi, G. Tejaswini  
* **Supervisor:** Dr. Rupesh Kumar, Professor, Department of ECE, SRM University-AP
```[cite: 1, 2, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 23]
