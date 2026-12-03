import cv2
import threading
import time
from ultralytics import YOLO

MODEL_PATH = r"E:\Shafin\University\L4T1\R&M\Project\PlantDiseaseDetection\best.pt"
PHONE_URL = "http://192.168.10.59:8080/video"   # IP Webcam stream

model = YOLO(MODEL_PATH)

HEALTHY_CLASSES = {
    "Apple leaf",
    "Bell_pepper leaf",
    "Blueberry leaf",
    "Cherry leaf",
    "Peach leaf",
    "Raspberry leaf",
    "Soyabean leaf",
    "Strawberry leaf",
    "Tomato leaf",
    "grape leaf"
}

CONFIDENCE = 0.50

GREEN = (0, 200, 0)
RED = (0, 0, 255)
YELLOW = (0, 220, 255)


class PhoneCamera:
    """Reads the phone stream in the background and keeps only the newest frame."""

    def __init__(self, url):
        self.cap = cv2.VideoCapture(url)
        self.cap.set(cv2.CAP_PROP_BUFFERSIZE, 1)
        self.frame = None
        self.running = True
        threading.Thread(target=self._update, daemon=True).start()

    def _update(self):
        while self.running:
            ok, frame = self.cap.read()
            if ok:
                self.frame = frame
            else:
                time.sleep(0.05)

    def read(self):
        return self.frame

    def is_opened(self):
        return self.cap.isOpened()

    def release(self):
        self.running = False
        self.cap.release()


cam = PhoneCamera(PHONE_URL)

if not cam.is_opened():
    print("ERROR: Cannot open phone stream. Check the IP, WiFi, and that IP Webcam is running.")
    exit()

print("Leaf Health Detector Started")
print("Press Q to quit")

while True:
    frame = cam.read()

    if frame is None:
        print("Waiting for phone video...")
        time.sleep(0.2)
        continue

    frame = frame.copy()

    # Make the window medium size (change 800 to make it bigger or smaller)
    h, w = frame.shape[:2]
    new_w = 800
    frame = cv2.resize(frame, (new_w, int(h * new_w / w)))

    results = model.predict(
        source=frame,
        conf=CONFIDENCE,
        imgsz=640,
        verbose=False
    )

    detected_categories = []
    detected_centers = []

    for result in results:
        for box in result.boxes:
            class_id = int(box.cls[0])
            confidence = float(box.conf[0])
            class_name = model.names[class_id]

            if class_name in HEALTHY_CLASSES:
                category = "HEALTHY"
                color = GREEN
            else:
                category = "DISEASED"
                color = RED

            detected_categories.append(category)

            x1, y1, x2, y2 = map(int, box.xyxy[0].tolist())

            # Calculate the centre of each detected object
            center_x = (x1 + x2) // 2
            center_y = (y1 + y2) // 2

            detected_centers.append((center_x, center_y))

            # Draw bounding box
            cv2.rectangle(frame, (x1, y1), (x2, y2), color, 3)
 
            # Draw centre point
            cv2.circle(frame, (center_x, center_y), 5, (255, 255, 0), -1)

            label = f"{category} {confidence * 100:.1f}%"
            text_y = max(y1 - 12, 25)
            cv2.putText(frame, label, (x1, text_y),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.7, color, 2)
            # =====================================
            # PLANT POSITION CALCULATION
            # =====================================

# =====================================
# PLANT POSITION CALCULATION
# =====================================

frame_center_x = frame.shape[1] // 2

# Draw camera centre line
cv2.line(
    frame,
    (frame_center_x, 65),
    (frame_center_x, frame.shape[0]),
    (255, 0, 0),
    2
)

if detected_centers:
    avg_x = sum(p[0] for p in detected_centers) // len(detected_centers)
    error = avg_x - frame_center_x

    if error < -50:
        direction = "LEFT"
    elif error > 50:
        direction = "RIGHT"
    else:
        direction = "CENTER"

    position_text = f"Position: {direction} | Error: {error}px"
else:
    direction = "NO PLANTS"
    position_text = "NO PLANTS DETECTED"

cv2.putText(
    frame,
    position_text,
    (20, 100),
    cv2.FONT_HERSHEY_SIMPLEX,
    0.7,
    (255, 255, 255),
    2
)

    if not detected_categories:
        status, status_color = "UNCERTAIN", YELLOW
    elif "DISEASED" in detected_categories:
        status, status_color = "DISEASED", RED
    else:
        status, status_color = "HEALTHY", GREEN

    cv2.rectangle(frame, (0, 0), (frame.shape[1], 65), (35, 35, 35), -1)
    cv2.putText(frame, "LEAF HEALTH: " + status, (20, 43),
                cv2.FONT_HERSHEY_SIMPLEX, 1, status_color, 2)

    cv2.imshow("Real-Time Leaf Health Detector", frame)

    if cv2.waitKey(1) & 0xFF == ord("q"):
        break

cam.release()
cv2.destroyAllWindows()