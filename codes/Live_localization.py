
import csv
import time
import joblib
import serial
import numpy as np
import pandas as pd

from collections import deque

# ==========================================
# CONFIGURATION
# ==========================================

SERIAL_PORT = "COM8"       # CHANGE THIS TO YOUR N3 COM PORT
BAUD_RATE = 115200

MODEL_FILE = "mine_localization_svm.joblib"

CSI_LENGTH = 384
EXPECTED_FEATURES = 193

WORKER_ID = "W001"

# N1 SoftAP MAC address
N1_MAC = "E0:8C:FE:E6:4E:BD"

# Optional: smooth displayed predictions
recent_predictions = deque(maxlen=5)

# ==========================================
# LOAD EXISTING SVM MODEL
# ==========================================

print("\n======================================")
print(" MINELINK LIVE WORKER LOCALIZATION")
print("======================================")

print("\nLoading existing SVM model...")

model = joblib.load(MODEL_FILE)

print("SVM model loaded successfully!")

if hasattr(model, "n_features_in_"):
    if model.n_features_in_ != EXPECTED_FEATURES:
        raise ValueError(
            f"Model expects {model.n_features_in_} features, "
            f"but expected {EXPECTED_FEATURES}."
        )

print("Expected features:", EXPECTED_FEATURES)

# ==========================================
# FEATURE EXTRACTION
# SAME METHOD USED DURING MODEL TRAINING
# ==========================================

def extract_features(csi_values, rssi):

    if len(csi_values) != CSI_LENGTH:
        return None

    values = np.array(csi_values, dtype=np.float64)

    # Convert 384 CSI values into 192 I/Q pairs
    pairs = values.reshape(-1, 2)

    # Same amplitude calculation as training
    amplitudes = np.sqrt(
        pairs[:, 0] ** 2 + pairs[:, 1] ** 2
    )

    features = amplitudes.tolist()

    # Append N1 RSSI
    features.append(float(rssi))

    if len(features) != EXPECTED_FEATURES:
        return None

    columns = (
        [f"csi_pair_{i+1}" for i in range(192)]
        + ["rssi_dbm"]
    )

    return pd.DataFrame(
        [features],
        columns=columns
    )

# ==========================================
# PARSE N3 CSI SERIAL RECORD
# ==========================================

def parse_serial_record(line):

    try:
        row = next(csv.reader([line]))

        # Expected format:
        # timestamp,worker_id,source_mac,packet_no,
        # rssi,csi_length,copied_length,"csi_data"

        if len(row) != 8:
            return None

        timestamp = int(row[0].strip())
        worker_id = row[1].strip()
        source_mac = row[2].strip().upper()

        packet_no = int(row[3].strip())
        rssi = int(row[4].strip())

        csi_length = int(row[5].strip())
        copied_length = int(row[6].strip())

        if worker_id != WORKER_ID:
            return None

        if source_mac != N1_MAC:
            return None

        if csi_length != CSI_LENGTH:
            return None

        if copied_length != CSI_LENGTH:
            return None

        csi_values = [
            int(value.strip())
            for value in row[7].split(",")
        ]

        if len(csi_values) != CSI_LENGTH:
            return None

        return {
            "timestamp": timestamp,
            "packet_no": packet_no,
            "rssi": rssi,
            "csi": csi_values
        }

    except (ValueError, IndexError, csv.Error):
        return None

# ==========================================
# PREDICT WORKER POSITION
# ==========================================

def predict_position(record):

    input_data = extract_features(
        record["csi"],
        record["rssi"]
    )

    if input_data is None:
        return None

    prediction = model.predict(input_data)[0]

    predicted_x, predicted_y = map(
        float,
        prediction.split("_")
    )

    return predicted_x, predicted_y

# ==========================================
# SMOOTH DISPLAYED POSITION
# ==========================================

def smooth_position(position):

    recent_predictions.append(position)

    positions = list(recent_predictions)

    x = np.mean([p[0] for p in positions])
    y = np.mean([p[1] for p in positions])

    return round(x, 2), round(y, 2)

# ==========================================
# MAIN LIVE LOCALIZATION
# ==========================================

def main():

    print("\nConnecting to N3...")

    try:
        ser = serial.Serial(
            SERIAL_PORT,
            BAUD_RATE,
            timeout=1
        )

    except serial.SerialException as error:

        print("\nSERIAL CONNECTION FAILED!")
        print(error)

        print("\nCheck:")
        print("1. Correct COM port")
        print("2. USB connection")
        print("3. Close Arduino Serial Monitor")

        return

    time.sleep(2)

    print("N3 connected successfully!")

    print("\nWaiting for valid CSI measurements...")

    received = 0
    predictions = 0

    try:

        while True:

            raw_line = ser.readline()

            if not raw_line:
                continue

            line = raw_line.decode(
                "utf-8",
                errors="ignore"
            ).strip()

            record = parse_serial_record(line)

            if record is None:
                continue

            received += 1

            position = predict_position(record)

            if position is None:
                continue

            predictions += 1

            smoothed_x, smoothed_y = smooth_position(
                position
            )

            print("\n======================================")

            print("LIVE WORKER LOCALIZATION")

            print("Worker ID       :", WORKER_ID)

            print(
                "CSI Packet      :",
                record["packet_no"]
            )

            print(
                "N1 RSSI         :",
                record["rssi"],
                "dBm"
            )

            print(
                "Raw Prediction  :",
                position
            )

            print("Predicted X     :", smoothed_x, "m")
            print("Predicted Y     :", smoothed_y, "m")

            print("Valid Samples   :", received)
            print("Predictions     :", predictions)

            print("======================================")

    except KeyboardInterrupt:

        print("\nLocalization stopped.")

    finally:

        ser.close()

        print("Serial connection closed.")


# ==========================================
# START PROGRAM
# ==========================================

if __name__ == "__main__":
    main()
