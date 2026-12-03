
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>

// =====================================
// WIFI SETTINGS
// =====================================

const char* ssid = "AGRI_ROBOT";
const char* password = "robot12345";

WebServer server(80);

// OTA LOGIN
const char* otaUser = "admin";
const char* otaPassword = "shafin123";

bool otaInProgress = false;
bool otaUploadAllowed = false;
bool otaUpdateSucceeded = false;

// =====================================
// LEFT BTS7960
// =====================================

#define L_RPWM 25
#define L_LPWM 26
#define L_REN  27
#define L_LEN  14

// =====================================
// RIGHT BTS7960
// =====================================

#define R_RPWM 32
#define R_LPWM 33
#define R_REN  18
#define R_LEN  19

// =====================================
// MOTOR SETTINGS
// =====================================

#define PWM_FREQ 15000
#define PWM_RES 8

#define MAX_PWM 150
#define RAMP_STEP 5
#define RAMP_INTERVAL 10
#define COMMAND_TIMEOUT 700

const bool INVERT_LEFT = true;
const bool INVERT_RIGHT = false;

// Adjustable global speed limit
int speedPercent = 70;
int maxSpeed = 105;

// =====================================
// MOTOR VARIABLES
// =====================================

int targetLeft = 0;
int targetRight = 0;

int currentLeft = 0;
int currentRight = 0;

unsigned long lastCommandTime = 0;
unsigned long lastRampTime = 0;

// =====================================
// MOTOR OUTPUT
// =====================================

void writeMotor(int rpwm, int lpwm, int speed, bool invert) {

  speed = constrain(speed, -255, 255);

  if (invert) {
    speed = -speed;
  }

  if (speed > 0) {
    ledcWrite(rpwm, speed);
    ledcWrite(lpwm, 0);
  }
  else if (speed < 0) {
    ledcWrite(rpwm, 0);
    ledcWrite(lpwm, -speed);
  }
  else {
    ledcWrite(rpwm, 0);
    ledcWrite(lpwm, 0);
  }
}

// =====================================
// UPDATE MOTORS
// =====================================

void updateMotors() {

  writeMotor(
    L_RPWM, L_LPWM,
    currentLeft, INVERT_LEFT
  );

  writeMotor(
    R_RPWM, R_LPWM,
    currentRight, INVERT_RIGHT
  );
}

// =====================================
// DRIVE CONTROL
// =====================================

void drive(int left, int right) {

  if (otaInProgress) return;

  targetLeft = constrain(left, -maxSpeed, maxSpeed);
  targetRight = constrain(right, -maxSpeed, maxSpeed);

  lastCommandTime = millis();
}

void stopCar() {
  drive(0, 0);
}

// =====================================
// SPEED CONTROL
// =====================================

void setSpeed(int percent) {

  speedPercent = constrain(percent, 0, 100);

  maxSpeed = map(speedPercent, 0, 100, 0, MAX_PWM);

  // Update current driving direction
  if (targetLeft != 0 || targetRight != 0) {

    int leftDirection = (targetLeft > 0) - (targetLeft < 0);
    int rightDirection = (targetRight > 0) - (targetRight < 0);

    targetLeft = leftDirection * maxSpeed;
    targetRight = rightDirection * maxSpeed;

    lastCommandTime = millis();
  }
}

// =====================================
// WEBPAGE
// =====================================

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">

  <meta name="viewport"
        content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">

  <meta name="theme-color" content="#151515">

  <title>AGRI ROBOT CONTROL</title>

  <style>

    * {
      box-sizing: border-box;
    }

    body {
      background: #151515;
      color: white;
      text-align: center;
      font-family: Arial, sans-serif;
      user-select: none;
      -webkit-user-select: none;
      -webkit-tap-highlight-color: transparent;
      padding: 10px;
      margin: 0;
    }

    h2 {
      color: #00e676;
      margin: 22px 0 8px;
    }

    p {
      color: #aaa;
      margin: 8px 0;
    }

    .speed-box {
      margin: 22px auto;
      width: 100%;
      max-width: 350px;
      padding: 15px;
      background: #252525;
      border-radius: 15px;
    }

    .speed-box h3 {
      margin: 4px 0 12px;
    }

    #speedValue {
      color: #00e676;
      font-size: 25px;
      font-weight: bold;
    }

    input[type="range"] {
      width: 90%;
      accent-color: #00e676;
      margin-top: 15px;
    }

    /* INDEPENDENT MOTOR CONTROL */

    .motor-calibration {
      width: 100%;
      max-width: 350px;
      margin: 20px auto;
      padding: 18px;
      background: #252525;
      border-radius: 15px;
    }

    .motor-calibration h3 {
      margin: 5px 0 15px;
    }

    .motor-control {
      margin: 18px 0;
      text-align: left;
    }

    .motor-control label {
      display: flex;
      justify-content: space-between;
      font-weight: bold;
    }

    .motor-control span {
      color: #00e676;
    }

    .motor-control input {
      width: 100%;
    }

    .manual-buttons {
      display: flex;
      gap: 10px;
      margin-top: 18px;
    }

    .manual-buttons button {
      flex: 1;
      padding: 13px 5px;
      border: none;
      border-radius: 10px;
      color: white;
      font-weight: bold;
      background: #00a152;
    }

    .manual-buttons .manual-stop {
      background: #d32f2f;
    }

    #manualStatus {
      color: #00e676;
      font-size: 14px;
      margin-top: 12px;
    }

    /* DIRECTION CONTROL */

    .control-pad {
      width: 100%;
      max-width: 350px;
      margin: 18px auto 10px;
      display: grid;
      grid-template-columns: repeat(3, minmax(0, 1fr));
      grid-template-rows: repeat(3, 72px);
      gap: 8px;
      touch-action: none;
    }

    .control-pad button {
      width: 100%;
      height: 72px;
      min-width: 0;
      margin: 0;
      padding: 0;
      border: none;
      border-radius: 14px;
      background: #333;
      color: white;
      font-size: 19px;
      font-weight: bold;
      touch-action: none;
    }

    .control-pad button:active {
      background: #00a152;
    }

    #forward  { grid-column: 2; grid-row: 1; }
    #left     { grid-column: 1; grid-row: 2; }
    #stop     { grid-column: 2; grid-row: 2; }
    #right    { grid-column: 3; grid-row: 2; }
    #backward { grid-column: 2; grid-row: 3; }

    .control-pad .stop {
      background: #d32f2f;
      font-size: 17px;
    }

    .hint {
      font-size: 14px;
      margin-top: 12px;
    }

    @media (max-width: 360px) {

      .control-pad {
        grid-template-rows: repeat(3, 64px);
        gap: 6px;
      }

      .control-pad button {
        height: 64px;
        font-size: 17px;
      }
    }

  </style>
</head>

<body>

  <h2>AGRI ROBOT</h2>
  <p>ESP32 Wireless Control</p>

  <!-- GLOBAL SPEED -->

  <div class="speed-box">

    <h3>Motor Speed Limit</h3>

    <div id="speedValue">70%</div>

    <input
      type="range"
      id="speedSlider"
      min="0"
      max="100"
      value="70"
      step="5"
    >

    <p>Maximum speed for both motors</p>

  </div>

  <!-- INDEPENDENT MOTOR SPEED -->

  <div class="motor-calibration">

    <h3>Independent Motor Control</h3>

    <div class="motor-control">

      <label>
        <span>Left Motor</span>
        <span id="leftMotorValue">0%</span>
      </label>

      <input
        type="range"
        id="leftMotorSlider"
        min="0"
        max="100"
        value="0"
        step="1"
      >

    </div>

    <div class="motor-control">

      <label>
        <span>Right Motor</span>
        <span id="rightMotorValue">0%</span>
      </label>

      <input
        type="range"
        id="rightMotorSlider"
        min="0"
        max="100"
        value="0"
        step="1"
      >

    </div>

    <div class="manual-buttons">

      <button type="button" id="applyManual">
        APPLY SPEED
      </button>

      <button type="button"
              id="stopManual"
              class="manual-stop">
        STOP MOTORS
      </button>

    </div>

    <p id="manualStatus">Motors stopped</p>

  </div>

  <!-- DIRECTION CONTROL -->

  <div class="control-pad">

    <button id="forward" type="button">UP</button>

    <button id="left" type="button">LEFT</button>

    <button id="stop" class="stop" type="button">STOP</button>

    <button id="right" type="button">RIGHT</button>

    <button id="backward" type="button">DOWN</button>

  </div>

  <p class="hint">Hold a direction to move</p>
  <p class="hint">Release to stop</p>

  <script>

    let timer = null;
    let active = false;

    // =====================================
    // BASIC COMMANDS
    // =====================================

    function sendCommand(cmd) {

      fetch('/' + cmd, {
        cache: 'no-store'
      }).catch(() => {});

    }

    // =====================================
    // MANUAL MOTOR CONTROL
    // =====================================

    const leftMotorSlider =
      document.getElementById('leftMotorSlider');

    const rightMotorSlider =
      document.getElementById('rightMotorSlider');

    const leftMotorValue =
      document.getElementById('leftMotorValue');

    const rightMotorValue =
      document.getElementById('rightMotorValue');

    const manualStatus =
      document.getElementById('manualStatus');

    let manualTimer = null;
    let manualActive = false;

    // Update displayed slider values

    leftMotorSlider.addEventListener('input', () => {

      leftMotorValue.innerText =
        leftMotorSlider.value + '%';

    });

    rightMotorSlider.addEventListener('input', () => {

      rightMotorValue.innerText =
        rightMotorSlider.value + '%';

    });

    // Send independent motor speeds

    function sendManualSpeed() {

      const left = leftMotorSlider.value;
      const right = rightMotorSlider.value;

      fetch('/manual?l=' + left + '&r=' + right, {
        cache: 'no-store'
      }).catch(() => {});

    }

    // Stop manual control

    function stopManualControl() {

      manualActive = false;

      if (manualTimer !== null) {

        clearInterval(manualTimer);
        manualTimer = null;

      }

      sendCommand('stop');

      manualStatus.innerText = 'Motors stopped';

    }

    // Apply independent motor speeds

    document.getElementById('applyManual')
      .addEventListener('click', () => {

        // Cancel existing directional movement

        release();

        if (manualTimer !== null) {

          clearInterval(manualTimer);
          manualTimer = null;

        }

        const left = Number(leftMotorSlider.value);
        const right = Number(rightMotorSlider.value);

        if (left === 0 && right === 0) {

          stopManualControl();
          return;

        }

        manualActive = true;

        sendManualSpeed();

        // Refresh command before 700ms safety timeout

        manualTimer = setInterval(() => {

          if (manualActive) {
            sendManualSpeed();
          }

        }, 200);

        manualStatus.innerText =
          'Left: ' + left + '% | Right: ' + right + '%';

      });

    // Manual STOP button

    document.getElementById('stopManual')
      .addEventListener('click', () => {

        stopManualControl();

      });

    // =====================================
    // DIRECTION CONTROL
    // =====================================

    function startMove(cmd) {

      if (active) return;

      // Stop independent manual mode first

      stopManualControl();

      active = true;

      sendCommand(cmd);

      timer = setInterval(() => {

        sendCommand(cmd);

      }, 200);

    }

    function release() {

      if (!active) return;

      active = false;

      if (timer !== null) {

        clearInterval(timer);
        timer = null;

      }

      sendCommand('stop');

    }

    ['forward', 'backward', 'left', 'right'].forEach(cmd => {

      const btn = document.getElementById(cmd);

      btn.addEventListener('pointerdown', e => {

        e.preventDefault();
        startMove(cmd);

      });

      btn.addEventListener('pointerup', release);
      btn.addEventListener('pointercancel', release);
      btn.addEventListener('pointerleave', release);
      btn.addEventListener('lostpointercapture', release);

      btn.addEventListener('contextmenu', e => {

        e.preventDefault();

      });

    });

    // Directional STOP

    document.getElementById('stop').addEventListener('pointerdown', e => {

      e.preventDefault();

      release();

      stopManualControl();

      sendCommand('stop');

    });

    // =====================================
    // GLOBAL SPEED SLIDER
    // =====================================

    const slider = document.getElementById('speedSlider');

    const speedValue = document.getElementById('speedValue');

    let speedTimer = null;

    slider.addEventListener('input', () => {

      const speed = slider.value;

      speedValue.innerText = speed + '%';

      if (speedTimer !== null) {

        clearTimeout(speedTimer);

      }

      speedTimer = setTimeout(() => {

        fetch('/speed?v=' + speed, {
          cache: 'no-store'
        }).catch(() => {});

        speedTimer = null;

      }, 60);

    });

    // =====================================
    // SAFETY WHEN PAGE LOSES FOCUS
    // =====================================

    function emergencyStop() {

      release();

      stopManualControl();

      sendCommand('stop');

    }

    window.addEventListener('blur', emergencyStop);

    document.addEventListener('visibilitychange', () => {

      if (document.hidden) {
        emergencyStop();
      }

    });

  </script>

</body>
</html>
)rawliteral";

// =====================================
// WEB SERVER ROUTES
// =====================================

void setupRoutes() {

  // MAIN PAGE

  server.on("/", HTTP_GET, []() {

    server.send_P(200, "text/html", webpage);

  });

  // FORWARD

  server.on("/forward", HTTP_GET, []() {

    drive(maxSpeed, maxSpeed);

    server.send(200, "text/plain", "Forward");

  });

  // BACKWARD

  server.on("/backward", HTTP_GET, []() {

    drive(-maxSpeed, -maxSpeed);

    server.send(200, "text/plain", "Backward");

  });

  // LEFT

  server.on("/left", HTTP_GET, []() {

    drive(-maxSpeed, maxSpeed);

    server.send(200, "text/plain", "Left");

  });

  // RIGHT

  server.on("/right", HTTP_GET, []() {

    drive(maxSpeed, -maxSpeed);

    server.send(200, "text/plain", "Right");

  });

  // STOP

  server.on("/stop", HTTP_GET, []() {

    stopCar();

    server.send(200, "text/plain", "Stopped");

  });

  // SPEED ADJUSTMENT

  server.on("/speed", HTTP_GET, []() {

    if (!server.hasArg("v")) {

      server.send(400, "text/plain", "Missing speed");

      return;

    }

    int value = server.arg("v").toInt();

    setSpeed(value);

    server.send(200, "text/plain", "Speed updated");

  });

  // DIRECT MOTOR CONTROL FOR LAPTOP INTEGRATION

  server.on("/drive", HTTP_GET, []() {

    if (!server.hasArg("l") || !server.hasArg("r")) {

      server.send(400, "text/plain", "Missing motor values");

      return;

    }

    int left = server.arg("l").toInt();
    int right = server.arg("r").toInt();

    drive(left, right);

    server.send(200, "text/plain", "OK");

  });

  // =====================================
  // INDEPENDENT LEFT AND RIGHT MOTOR SPEED
  // =====================================

  server.on("/manual", HTTP_GET, []() {

    if (otaInProgress) {

      server.send(503, "text/plain", "OTA update in progress");

      return;

    }

    if (!server.hasArg("l") || !server.hasArg("r")) {

      server.send(400, "text/plain", "Missing motor values");

      return;

    }

    int leftPercent = server.arg("l").toInt();
    int rightPercent = server.arg("r").toInt();

    leftPercent = constrain(leftPercent, 0, 100);
    rightPercent = constrain(rightPercent, 0, 100);

    // Convert percentages into PWM targets.
    // Global speed remains the maximum limit.

    int leftPWM = map(leftPercent, 0, 100, 0, maxSpeed);
    int rightPWM = map(rightPercent, 0, 100, 0, maxSpeed);

    drive(leftPWM, rightPWM);

    server.send(200, "text/plain", "Manual motor speeds applied");

  });

  // =====================================
  // WEB OTA FIRMWARE UPDATE
  // Open http://192.168.4.1/update
  // =====================================

  server.on("/update", HTTP_GET, []() {

    if (!server.authenticate(otaUser, otaPassword)) {

      return server.requestAuthentication();

    }

    const char updatePage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>

  <meta charset="UTF-8">

  <meta name="viewport" content="width=device-width, initial-scale=1">

  <title>AGRI ROBOT Firmware Update</title>

  <style>

    body {
      background:#151515;
      color:white;
      font-family:Arial,sans-serif;
      text-align:center;
      padding:24px 12px;
    }

    .box {
      max-width:420px;
      margin:25px auto;
      padding:22px;
      background:#252525;
      border-radius:15px;
    }

    h2 {
      color:#00e676;
    }

    input {
      display:block;
      width:100%;
      margin:20px 0;
      color:white;
    }

    button {
      width:100%;
      padding:14px;
      border:0;
      border-radius:10px;
      background:#00a152;
      color:white;
      font-weight:bold;
      font-size:16px;
    }

    p {
      color:#bbb;
      line-height:1.5;
    }

  </style>

</head>

<body>

  <h2>AGRI ROBOT</h2>

  <div class="box">

    <h3>Firmware Update</h3>

    <p>Choose the ESP32 compiled firmware file (.bin).</p>

    <form method="POST"
          action="/update"
          enctype="multipart/form-data">

      <input type="file"
             name="firmware"
             accept=".bin"
             required>

      <button type="submit">UPLOAD FIRMWARE</button>

    </form>

    <p>Keep the robot stationary and powered during the update.</p>

  </div>

</body>
</html>
)rawliteral";

    server.send_P(200, "text/html", updatePage);

  });

  // OTA POST HANDLER

  server.on("/update", HTTP_POST, []() {

    if (!server.authenticate(otaUser, otaPassword)) {

      return server.requestAuthentication();

    }

    if (!otaUploadAllowed) {

      server.send(409, "text/plain",
                  "Update rejected or upload failed. Check that both tracks are stopped, restart the ESP32 if necessary, and try again.");

      otaInProgress = false;

      // Re-enable drivers after a rejected or failed update

      digitalWrite(L_REN, HIGH);
      digitalWrite(L_LEN, HIGH);
      digitalWrite(R_REN, HIGH);
      digitalWrite(R_LEN, HIGH);

      return;

    }

    if (!otaUpdateSucceeded || Update.hasError()) {

      server.send(500, "text/plain",
                  "Firmware update failed. The existing firmware should remain available. Restart the ESP32 and try again.");

      otaInProgress = false;

      digitalWrite(L_REN, HIGH);
      digitalWrite(L_LEN, HIGH);
      digitalWrite(R_REN, HIGH);
      digitalWrite(R_LEN, HIGH);

      return;

    }

    server.send(200, "text/plain",
                "Firmware uploaded successfully. AGRI ROBOT is restarting.");

    delay(800);

    ESP.restart();

  }, []() {

    HTTPUpload& upload = server.upload();

    if (!server.authenticate(otaUser, otaPassword)) {

      otaUploadAllowed = false;

      return;

    }

    if (upload.status == UPLOAD_FILE_START) {

      otaUploadAllowed = false;
      otaUpdateSucceeded = false;

      // Require all motor targets and actual PWM outputs to be zero

      if (targetLeft != 0 || targetRight != 0 ||
          currentLeft != 0 || currentRight != 0) {

        return;

      }

      otaInProgress = true;

      if (Update.begin(UPDATE_SIZE_UNKNOWN)) {

        otaUploadAllowed = true;

        // Disable both motor drivers during firmware writing

        digitalWrite(L_REN, LOW);
        digitalWrite(L_LEN, LOW);

        digitalWrite(R_REN, LOW);
        digitalWrite(R_LEN, LOW);

      }
      else {

        otaInProgress = false;
        otaUploadAllowed = false;

      }

    }

    else if (upload.status == UPLOAD_FILE_WRITE) {

      if (otaUploadAllowed) {

        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {

          otaUploadAllowed = false;

          Update.abort();

        }

      }

    }

    else if (upload.status == UPLOAD_FILE_END) {

      if (otaUploadAllowed) {

        otaUpdateSucceeded = Update.end(true);

      }

    }

    else if (upload.status == UPLOAD_FILE_ABORTED) {

      otaUploadAllowed = false;
      otaUpdateSucceeded = false;

      Update.abort();

      otaInProgress = false;

      digitalWrite(L_REN, HIGH);
      digitalWrite(L_LEN, HIGH);

      digitalWrite(R_REN, HIGH);
      digitalWrite(R_LEN, HIGH);

    }

  });

  // NOT FOUND

  server.onNotFound([]() {

    server.send(404, "text/plain", "Not Found");

  });

}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // MOTOR ENABLE PINS

  pinMode(L_REN, OUTPUT);
  pinMode(L_LEN, OUTPUT);

  pinMode(R_REN, OUTPUT);
  pinMode(R_LEN, OUTPUT);

  // DISABLE DRIVERS DURING INITIALIZATION

  digitalWrite(L_REN, LOW);
  digitalWrite(L_LEN, LOW);

  digitalWrite(R_REN, LOW);
  digitalWrite(R_LEN, LOW);

  // PWM INITIALIZATION (ESP32 CORE 3.x)

  bool pwmOK = true;

  pwmOK &= ledcAttach(L_RPWM, PWM_FREQ, PWM_RES);
  pwmOK &= ledcAttach(L_LPWM, PWM_FREQ, PWM_RES);

  pwmOK &= ledcAttach(R_RPWM, PWM_FREQ, PWM_RES);
  pwmOK &= ledcAttach(R_LPWM, PWM_FREQ, PWM_RES);

  if (!pwmOK) {

    Serial.println("ERROR: PWM initialization failed!");

    while (true) {

      delay(1000);

    }

  }

  updateMotors();

  // ENABLE MOTOR DRIVERS

  digitalWrite(L_REN, HIGH);
  digitalWrite(L_LEN, HIGH);

  digitalWrite(R_REN, HIGH);
  digitalWrite(R_LEN, HIGH);

  // WIFI ACCESS POINT

  WiFi.mode(WIFI_AP);

  WiFi.softAP(ssid, password);

  Serial.println();
  Serial.println("========================");
  Serial.println(" AGRI ROBOT STARTED");
  Serial.println("========================");

  Serial.print("WiFi: ");
  Serial.println(ssid);

  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  setupRoutes();

  server.begin();

  lastCommandTime = millis();

}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  server.handleClient();

  // COMMUNICATION SAFETY TIMEOUT

  if (millis() - lastCommandTime > COMMAND_TIMEOUT) {

    targetLeft = 0;
    targetRight = 0;

  }

  // SMOOTH MOTOR ACCELERATION

  if (millis() - lastRampTime >= RAMP_INTERVAL) {

    lastRampTime = millis();

    if (currentLeft < targetLeft) {

      currentLeft = min(
        currentLeft + RAMP_STEP,
        targetLeft
      );

    }
    else if (currentLeft > targetLeft) {

      currentLeft = max(
        currentLeft - RAMP_STEP,
        targetLeft
      );

    }

    if (currentRight < targetRight) {

      currentRight = min(
        currentRight + RAMP_STEP,
        targetRight
      );

    }
    else if (currentRight > targetRight) {

      currentRight = max(
        currentRight - RAMP_STEP,
        targetRight
      );

    }

    updateMotors();

  }

}
