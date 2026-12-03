# Agri Rover

Prototype smart agricultural rover for field mobility and crop leaf disease detection, built as part of robotics and mechatronics development.

## Current Status

- **Developed:**
  - Running robot drive and web/OTA control firmware (`AGRI_ROBOT_WEB_OTA.ino`)
  - Crop leaf disease detection script and trained model weights (`leaf_phone.py`, `best.pt`)
- **Working On:**
  - Automation mechanism
- **Future Update:**
  - Spraying mechanism

## Repository Files

- `AGRI_ROBOT_WEB_OTA.ino` — Microcontroller firmware with web control and Over-The-Air (OTA) update support.
- `leaf_phone.py` — Python script running leaf disease detection using the trained model.
- `best.pt` — Trained PyTorch / Ultralytics YOLO model weights for leaf disease detection.

## Getting Started

### 1. Firmware (`AGRI_ROBOT_WEB_OTA.ino`)
1. Open `AGRI_ROBOT_WEB_OTA.ino` in the Arduino IDE.
2. Install the required board package and libraries for your controller and web/OTA setup.
3. Configure your Wi-Fi credentials / network settings as needed, then flash to the board.

### 2. Leaf Disease Detection (`leaf_phone.py` + `best.pt`)
1. Set up a Python environment with the dependencies used in `leaf_phone.py` (such as `ultralytics` / `torch` and OpenCV).
2. Keep `best.pt` in the expected path (or update the model path inside `leaf_phone.py`).
3. Run the script:
   ```bash
   python leaf_phone.py
