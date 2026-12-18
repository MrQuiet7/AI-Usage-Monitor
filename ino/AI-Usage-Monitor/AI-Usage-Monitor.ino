#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <driver/temperature_sensor.h>

// =====================================
// Temperature Sensor
// =====================================

temperature_sensor_handle_t temp_sensor = NULL;
bool tempSensorReady = false;

unsigned long lastTempRead = 0;
const unsigned long TEMP_INTERVAL = 30000;

// =====================================
// Wi-Fi settings
// =====================================

const char* WIFI_SSID = "SSID";
const char* WIFI_PASSWORD = "PASSWORD";

// =====================================
// Mac server
// =====================================

const char* SERVER_URL =
  "http://192.168.1.8:8765/usage?token=YOUR_TOKEN";

// =====================================
// Pins
// =====================================

#define METER_PIN 4
#define LED_PIN   5

// =====================================
// Gauge calibration
// =====================================

int currentPWM = 0;
int currentPercent = -1;

int percentToPWM(int percent) {

  percent = constrain(percent, 0, 100);

  if (percent <= 50) {
    return map(percent, 0, 50, 240, 89);
  }

  return map(percent, 50, 100, 89, 0);
}

// =====================================
// Timing
// =====================================

const unsigned long UPDATE_INTERVAL = 15000;
const unsigned long DATA_TIMEOUT = 300000;
const unsigned long WIFI_RETRY_INTERVAL = 10000;

unsigned long lastUpdate = 0;
unsigned long lastWiFiRetry = 0;
unsigned long lastValidData = 0;

// =====================================
// System states
// =====================================

enum SystemState {
  LOADING,
  ONLINE,
  HOLDING,
  STANDBY
};

SystemState systemState = LOADING;

bool wasConnected = false;
bool hasValidData = false;

unsigned long stateSince = 0;
bool loadingHasTimeout = false;

// =====================================
// Loading animation
// =====================================

int animationPWM = 0;
int animationDirection = 1;

unsigned long lastAnimationStep = 0;

const unsigned long ANIMATION_INTERVAL = 20;
const int ANIMATION_STEP = 2;

// =====================================
// Pending data after standby
// =====================================

bool pendingData = false;
int pendingPercent = -1;

unsigned long pendingDisplayTime = 0;

const unsigned long LOADING_BEFORE_DISPLAY = 1500;

// =====================================
// Fetch scheduling
// =====================================

bool fetchImmediately = true;

// =====================================
// Start loading
// =====================================

void startLoading(bool hasTimeout) {

  systemState = LOADING;

  stateSince = millis();
  loadingHasTimeout = hasTimeout;

  animationPWM = currentPWM;
  animationDirection = 1;

  lastAnimationStep = 0;

  Serial.println("Loading animation started.");
}

// =====================================
// Loading animation update
// =====================================

void updateLoadingAnimation() {

  if (systemState != LOADING) {
    return;
  }

  unsigned long now = millis();

  if (now - lastAnimationStep < ANIMATION_INTERVAL) {
    return;
  }

  lastAnimationStep = now;

  animationPWM += animationDirection * ANIMATION_STEP;

  if (animationPWM >= 240) {
    animationPWM = 240;
    animationDirection = -1;
  }

  if (animationPWM <= 0) {
    animationPWM = 0;
    animationDirection = 1;
  }

  currentPWM = animationPWM;

  ledcWrite(METER_PIN, animationPWM);
}

// =====================================
// Move gauge to percentage
// =====================================

void moveGauge(int percent) {

  percent = constrain(percent, 0, 100);

  int targetPWM = percentToPWM(percent);

  Serial.printf(
    "Remaining: %d%% | Target PWM: %d\n",
    percent,
    targetPWM
  );

  while (currentPWM != targetPWM) {

    if (currentPWM < targetPWM) {
      currentPWM++;
    } else {
      currentPWM--;
    }

    ledcWrite(METER_PIN, currentPWM);

    delay(8);
  }

  currentPercent = percent;
}

// =====================================
// LED control
// =====================================

void updateLED(int remaining) {

  if (remaining <= 10) {

    digitalWrite(LED_PIN, HIGH);

    Serial.println("WARNING: 10% or less remaining!");

  } else {

    digitalWrite(LED_PIN, LOW);
  }
}

// =====================================
// Enter standby
// =====================================

void enterStandby() {

  Serial.println("Entering STANDBY.");

  systemState = STANDBY;

  ledcWrite(METER_PIN, 0);

  currentPWM = 0;
  currentPercent = -1;

  digitalWrite(LED_PIN, LOW);

  pendingData = false;
  loadingHasTimeout = false;
}

// =====================================
// Apply valid data
// =====================================

void applyUsage(int remaining) {

  moveGauge(remaining);

  updateLED(remaining);

  currentPercent = remaining;

  lastValidData = millis();
  hasValidData = true;

  systemState = ONLINE;

  loadingHasTimeout = false;
  pendingData = false;

  Serial.println("System ONLINE.");
}

// =====================================
// Wi-Fi connection
// =====================================

void beginWiFi() {

  Serial.println("Connecting to Wi-Fi...");

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.setAutoReconnect(true);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

// =====================================
// Wi-Fi monitoring
// =====================================

void monitorWiFi() {

  unsigned long now = millis();

  bool connected = WiFi.status() == WL_CONNECTED;

  // Wi-Fi disconnected
  if (!connected) {

    if (wasConnected) {

      Serial.println("Wi-Fi lost!");

      wasConnected = false;

      pendingData = false;

      // Animate indefinitely while Wi-Fi is unavailable
      startLoading(false);
    }

    // Retry Wi-Fi connection
    if (now - lastWiFiRetry >= WIFI_RETRY_INTERVAL) {

      lastWiFiRetry = now;

      Serial.println("Retrying Wi-Fi...");

      WiFi.reconnect();
    }

    return;
  }

  // Wi-Fi has just connected
  if (!wasConnected) {

    wasConnected = true;

    Serial.println("Wi-Fi connected!");

    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    Serial.print("Signal strength: ");
    Serial.println(WiFi.RSSI());

    // Start a new five-minute search window
    startLoading(true);

    fetchImmediately = true;
  }
}

// =====================================
// Fetch usage from Mac server
// =====================================

bool fetchUsage(int &remaining) {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  HTTPClient http;

  http.begin(SERVER_URL);
  http.setTimeout(5000);

  int httpCode = http.GET();

  bool success = false;

  if (httpCode == HTTP_CODE_OK) {

    String payload = http.getString();

    JsonDocument doc;

    DeserializationError error =
      deserializeJson(doc, payload);

    if (!error && doc["status"] == "ok") {

      int value = doc["remainingPercent"] | -1;

      if (value >= 0 && value <= 100) {

        remaining = value;
        success = true;

      } else {

        Serial.println("Invalid percentage received.");
      }

    } else {

      Serial.println("JSON parsing failed.");
    }

  } else {

    Serial.printf("HTTP error: %d\n", httpCode);
  }

  http.end();

  return success;
}

// =====================================
// Check Mac server
// =====================================

void checkServer() {

  unsigned long now = millis();

  int remaining = -1;

  Serial.println("Checking Mac server...");

  bool wasStandby = systemState == STANDBY;

  bool success = fetchUsage(remaining);

  if (success) {

    Serial.printf("Received: %d%% remaining\n", remaining);

    if (wasStandby) {

      // Animate briefly before displaying new data
      pendingPercent = remaining;
      pendingData = true;

      lastValidData = millis();
      hasValidData = true;

      startLoading(false);

      pendingDisplayTime =
        millis() + LOADING_BEFORE_DISPLAY;

      return;
    }

    applyUsage(remaining);

    return;
  }

  Serial.println("Mac server unavailable.");

  if (systemState == ONLINE) {

    systemState = HOLDING;

    Serial.println("Holding last valid data.");
  }

  // If we were loading after Wi-Fi reconnection,
  // keep animating until the five-minute deadline.
  if (systemState == LOADING) {

    if (loadingHasTimeout &&
        now - stateSince >= DATA_TIMEOUT) {

      enterStandby();
    }

    return;
  }

  // Hold last valid data for five minutes
  if (systemState == HOLDING &&
      hasValidData &&
      now - lastValidData >= DATA_TIMEOUT) {

    enterStandby();
  }
}

// =====================================
// Setup
// =====================================

void setup() {

  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Temperature sensor
  temperature_sensor_config_t temp_config =
    TEMPERATURE_SENSOR_CONFIG_DEFAULT(10, 50);

  if (temperature_sensor_install(
        &temp_config, &temp_sensor) == ESP_OK) {

    if (temperature_sensor_enable(temp_sensor) == ESP_OK) {

      tempSensorReady = true;

      Serial.println("Temperature sensor ready.");
    }
  }

  // Gauge PWM
  ledcAttach(METER_PIN, 1000, 8);
  ledcWrite(METER_PIN, 0);

  // Initial state
  stateSince = millis();

  startLoading(false);

  beginWiFi();

  lastWiFiRetry = millis();
  lastUpdate = millis();

  Serial.println("AI Usage Monitor started.");
}

// =====================================
// Main loop
// =====================================

void loop() {

  unsigned long now = millis();

  // ---------------------------------
  // 1. Wi-Fi monitoring
  // ---------------------------------

  monitorWiFi();

  // ---------------------------------
  // 2. Loading animation
  // ---------------------------------

  updateLoadingAnimation();

  // ---------------------------------
  // 3. Display pending data
  // ---------------------------------

  if (pendingData &&
      (long)(now - pendingDisplayTime) >= 0) {

    int value = pendingPercent;

    pendingData = false;

    applyUsage(value);
  }

  // ---------------------------------
  // 4. Check server every 60 seconds
  // ---------------------------------

  if (WiFi.status() == WL_CONNECTED) {

    if (fetchImmediately ||
        now - lastUpdate >= UPDATE_INTERVAL) {

      fetchImmediately = false;
      lastUpdate = millis();

      checkServer();
    }
  }

  // ---------------------------------
  // 5. Five-minute timeout
  // ---------------------------------

  now = millis();

  if (systemState == HOLDING &&
      hasValidData &&
      now - lastValidData >= DATA_TIMEOUT) {

    enterStandby();
  }

  if (systemState == LOADING &&
      loadingHasTimeout &&
      !pendingData &&
      now - stateSince >= DATA_TIMEOUT) {

    enterStandby();
  }

  // ---------------------------------
  // 6. Temperature every 30 seconds
  // ---------------------------------

  if (tempSensorReady &&
      now - lastTempRead >= TEMP_INTERVAL) {

    lastTempRead = now;

    float temperature = 0;

    if (temperature_sensor_get_celsius(
          temp_sensor, &temperature) == ESP_OK) {

      Serial.print("Chip Temperature: ");
      Serial.print(temperature);
      Serial.println(" °C");
    }
  }

  delay(5);
}
