import serial
import csv
import time
import os

# ==========================================
# SERIAL CONFIGURATION
# ==========================================

SERIAL_PORT = "COM8"
BAUD_RATE = 115200

OUTPUT_FILE = "mine_csi_dataset.csv"

TARGET_SAMPLES = 300


# ==========================================
# DATA COLLECTION
# ==========================================

def collect_data():

    print("\n==========================================")
    print("    UNDERGROUND MINE LOCALIZATION")
    print("       CSI + RSSI DATA COLLECTION")
    print("==========================================")

    # Get ground-truth coordinates
    x_coordinate = float(input("\nEnter X coordinate (meters): "))
    y_coordinate = float(input("Enter Y coordinate (meters): "))

    print(f"\nSelected Position: X={x_coordinate}, Y={y_coordinate}")
    print(f"Target samples: {TARGET_SAMPLES}")

    esp32 = None
    csv_file = None

    try:

        # Connect to ESP32
        esp32 = serial.Serial(
            SERIAL_PORT,
            BAUD_RATE,
            timeout=2
        )

        time.sleep(2)

        print("\nESP32 connected successfully!")
        print("Waiting for CSV header...")

        # Check whether dataset already exists
        file_exists = (
            os.path.exists(OUTPUT_FILE)
            and os.path.getsize(OUTPUT_FILE) > 0
        )

        csv_file = open(
            OUTPUT_FILE,
            "a",
            newline="",
            encoding="utf-8"
        )

        writer = csv.writer(csv_file)

        # Write header only for a new dataset
        if not file_exists:

            header = [
                "timestamp_ms",
                "worker_id",
                "receiver_id",
                "network_id",
                "packet_no",
                "rssi_dbm",
                "csi_length",
                "csi_bytes_copied",
                "csi_data",
                "x_coordinate",
                "y_coordinate"
            ]

            writer.writerow(header)
            csv_file.flush()

        header_received = False
        records_saved = 0

        print("\nWaiting for CSI measurements...")

        while records_saved < TARGET_SAMPLES:

            line = esp32.readline().decode(
                "utf-8",
                errors="replace"
            ).strip()

            if not line:
                continue

            # Wait for ESP32 CSV header
            if not header_received:

                if line.startswith("timestamp_ms,"):

                    header_received = True

                    print("\nCSV header received!")
                    print("Data collection started.\n")

                continue

            # Process CSI records
            if line and line[0].isdigit():

                try:

                    row = next(csv.reader([line]))

                    if len(row) != 9:
                        continue

                    # Add ground-truth coordinates
                    row.append(x_coordinate)
                    row.append(y_coordinate)

                    writer.writerow(row)

                    records_saved += 1

                    # Flush periodically
                    if records_saved % 10 == 0:
                        csv_file.flush()

                    print(
                        f"Position ({x_coordinate}, {y_coordinate})"
                        f" | Samples: {records_saved}/{TARGET_SAMPLES}"
                    )

                except csv.Error:

                    print("Invalid CSV record skipped.")

        csv_file.flush()

        print("\n==========================================")
        print("DATA COLLECTION COMPLETED")
        print("==========================================")

        print(f"Position: ({x_coordinate}, {y_coordinate})")
        print(f"Samples collected: {records_saved}")
        print(f"Dataset: {OUTPUT_FILE}")

    except serial.SerialException as error:

        print("\nSerial connection error:", error)

    except KeyboardInterrupt:

        print("\nData collection interrupted.")

    except ValueError:

        print("\nInvalid coordinate. Please enter numeric values.")

    finally:

        if esp32 is not None and esp32.is_open:
            esp32.close()

        if csv_file is not None:
            csv_file.close()

        print("\nCSV file saved:", OUTPUT_FILE)


# ==========================================
# MAIN
# ==========================================

if __name__ == "__main__":

    collect_data()