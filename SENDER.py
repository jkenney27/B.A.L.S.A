from ultralytics import YOLO
from picamera2 import Picamera2
import serial
import time
import csv
from datetime import datetime
import cv2

# =========================
# YOLO MODEL
# =========================
model = YOLO("best.pt")

# =========================
# SERIAL TO ESP32
# =========================
print("Opening Serial...")
try:
    esp = serial.Serial('/dev/ttyUSB0', 115200, timeout=1)
    time.sleep(2)
    print("Serial Connected")
except:
    esp = None
    print("WARNING: Serial not connected")

# =========================
# CAMERA SETUP
# =========================
print("Starting Camera...")
picam2 = Picamera2()

picam2.configure(
    picam2.create_preview_configuration(
        main={
            "format": "BGR888",   # needed for OpenCV display
            "size": (320, 240)    # adjust for speed/quality
        }
    )
)

picam2.start()
time.sleep(2)

print("Camera Started with Preview (Press Q to exit)")

# =========================
# CSV LOG FILE
# =========================
log_file = "detection_log.csv"

try:
    with open(log_file, "x", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["Timestamp", "Status"])
except:
    pass

print("System Running...")

last_check = time.time()

# =========================
# MAIN LOOP
# =========================
while True:
    frame = picam2.capture_array()

    # =========================
    # SHOW CAMERA (NO DRAWING)
    # =========================
    cv2.imshow("Fish Detection Camera", frame)

    # Exit key
    if cv2.waitKey(1) & 0xFF == ord('q'):
        print("Exiting...")
        break

    # =========================
    # YOLO DETECTION (every 10 sec)
    # =========================
    if time.time() - last_check >= 10:

        results = model(frame)

        fish_found = False

        for r in results:
            for box in r.boxes:
                cls = int(box.cls[0])
                label = model.names[cls]

                if label == "fish":
                    fish_found = True
                    break

        # =========================
        # MESSAGE
        # =========================
        if fish_found:
            message = "FISH DETECTED"
        else:
            message = "NO FISH DETECTED"

        # =========================
        # SEND TO ESP32
        # =========================
        if esp:
            esp.write((message + "\n").encode("utf-8"))

        # =========================
        # LOG TO CSV
        # =========================
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")

        with open(log_file, "a", newline="") as f:
            writer = csv.writer(f)
            writer.writerow([timestamp, message])

        print(f"{timestamp} -> {message}")

        last_check = time.time()

    # Small delay to reduce CPU load
    time.sleep(0.01)

# =========================
# CLEANUP
# =========================
picam2.stop()
cv2.destroyAllWindows()

if esp:
    esp.close()
