#include <WiFi.h>
#include <HTTPClient.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <ArduinoJson.h>
#include <time.h>

// ═══════════════════════════════════════════════════════════════════════════
// VigiLERT Motorcycle Module - FINAL PRODUCTION VERSION (FIXED)
// ═══════════════════════════════════════════════════════════════════════════
// ✅ Synchronized with Dashboard.vue
// ✅ All features: Crash, Anti-theft, Engine control
// ✅ Correct Firebase paths
// ✅ FIXED: Faster engine control response (50ms check, 300ms HTTP timeout)
// ✅ FIXED: Balanced security timeouts (10-15s instead of 3-5s)
// ✅ FIXED: Vibration sensor with INPUT_PULLUP and diagnostics
// ✅ FIXED: WiFi watchdog with alert before shutdown
// ═══════════════════════════════════════════════════════════════════════════

// ── Hardware feature flags ─────────────────────────────────────────────────
// Set to false if the sensor is not physically connected, to bypass it
#define MPU6050_ENABLED true   // Set false to bypass crash detection (no MPU6050 wired)

// ── Security feature flags ─────────────────────────────────────────────────
// Set SECURITY_SHUTDOWNS_ENABLED to false to disable ALL automatic engine
// shutdowns (WiFi watchdog, helmet timeout, security violations).
// Use this when testing the relay/engine without helmet or stable WiFi.
// Set back to true for production deployment.
#define SECURITY_SHUTDOWNS_ENABLED true

// WiFi Configuration
const char* ssid = "DPWH";
const char* password = "123456789000";

// Firebase Configuration
const String firebaseHost = "https://vigilance-shield-default-rtdb.firebaseio.com";
const String userUID = "DMIARybyNHVhzwAmrx2QQjdpSb13";
const String firebaseAuth = "";

// ✅ Emergency contacts are fetched from Firebase (users/{uid}/emergencyContacts)
// No hardcoded phone number needed — contacts are managed via the web dashboard

// ── Pin Assignments ────────────────────────────────────────────────────────
// SINGLE RELAY wired in series with the ignition key switch circuit
//
// Wiring:  Battery → Key Switch → Relay → Ignition coil
//
// Relay ENERGIZED (LOW)   = contact CLOSED = ignition circuit complete = engine runs
// Relay DE-ENERGIZED (HIGH) = contact OPEN  = ignition cut = engine stops (even if key is ON)
//
// The relay STAYS LOW the entire time the engine is running.
// Writing HIGH immediately cuts the ignition — this is how remote stop works.
// ── Relay Logic Configuration ──────────────────────────────────────────────
// Inverted to match your ignition key switch circuit:
// HIGH = Relay allows ignition circuit complete → Engine RUNS
// LOW  = Relay cuts ignition circuit → Engine STOPS / Ignition cut
const int RELAY_ENGINE_ON   = HIGH;
const int RELAY_ENGINE_OFF  = LOW;

const int relayPin          = 13;   // Ignition relay (stays ON while engine runs)
const int buzzerPin         = 14;   // Buzzer (GPIO14, not a strapping pin)
const int lightIndicatorPin = 2;    // Status LED
const int vibrationSensorPin = 15;  // SW-420 vibration sensor

// ignitionRelayPin alias — both names refer to the same single relay
#define ignitionRelayPin relayPin

// GSM module pins (UART2)
#define GSM_RX 4
#define GSM_TX 5
HardwareSerial gsmSerial(2);

// GPS module pins (UART1)
HardwareSerial gpsSerial(1);
TinyGPSPlus gps;

// MPU6050
Adafruit_MPU6050 mpu;
sensors_event_t accel, gyro, temp;

// Engine control
bool engineRunning = false;
bool crashDetected = false;
const float ACCEL_THRESHOLD = 29.4; // True 3.0g impact threshold (3.0 * 9.80665 m/s^2)
// ✅ OPTIONAL: Physical key monitoring (comment out if not using)
// const int physicalKeyPin = 14;  // Physical key switch input
// bool lastKeyState = LOW;

// Current sensor readings
float currentRoll = 0.0;
float currentPitch = 0.0;
float currentLeanAngle = 0.0;
float currentTotalAccel = 9.80665;
uint64_t getEpochTimestamp();

// MPU6050 mounting baseline calibration & I2C self-recovery state
uint8_t mpuI2cAddr = 0x68;
bool mpuCalibrated = false;
float mpuBaseUx = 0.0;
float mpuBaseUy = 0.0;
float mpuBaseUz = 1.0;
float mpuBaseRoll = 0.0;
float mpuBasePitch = 0.0;
float mpuBaseGravity = 9.80665;
unsigned long lastMpuRecoverAttempt = 0;

// GPS speed
float currentSpeed = 0.0;
unsigned long lastGPSUpdate = 0;
const unsigned long GPS_UPDATE_INTERVAL = 200;  // Fast 200ms polling for zero-lag NMEA speed updates

// ✅ NEW: Trip tracking
struct TripData {
  double fromLat = 0.0;
  double fromLng = 0.0;
  double toLat = 0.0;
  double toLng = 0.0;
  uint64_t startTime = 0;
  uint64_t endTime = 0;
  float maxSpeed = 0.0;
  float totalDistance = 0.0;
  bool isActive = false;
  bool hasValidStart = false;
};

TripData currentTrip;
double lastValidLat = 0.0;
double lastValidLng = 0.0;

// Crash detection timing
unsigned long lastCrashTime = 0;
const unsigned long CRASH_COOLDOWN = 3000;  // ✅ Reduced to 3 seconds for faster re-detection

// Alcohol detection
bool alcoholDetected = false;
bool lastAlcoholState = false;
unsigned long lastAlcoholCheck = 0;
const unsigned long ALCOHOL_CHECK_INTERVAL = 500;  // 500ms — matches helmet 500ms write rate for immediate shutdown

// ✅ ENHANCED: Comprehensive security system with BALANCED timeouts
bool helmetConnected = false;
unsigned long lastHelmetCheck = 0;
const unsigned long HELMET_CHECK_INTERVAL = 2500;  // 2.5s — reliable without choking HTTP queue
uint64_t lastHelmetHeartbeat = 0;
const unsigned long HELMET_TIMEOUT = 20000;  // 20s - prevents false engine cut-off on WiFi jitter
const unsigned long HELMET_FORCE_OFF_TIMEOUT = 20000;
unsigned long lastHelmetUpdateTime = 0;
bool helmetStatusForcedOff = false;

// WiFi connection monitoring
unsigned long lastWiFiCheck = 0;
unsigned long lastWiFiConnected = 0;
const unsigned long WIFI_CHECK_INTERVAL = 1000;
const unsigned long WIFI_TIMEOUT = 20000;  // 20s — tolerates brief WiFi hiccups

// WiFi Watchdog
bool wifiWatchdogActive = false;
unsigned long wifiDisconnectedTime = 0;
const unsigned long WIFI_WATCHDOG_TIMEOUT = 15000;  // 15s before engine cut
const unsigned long WIFI_WATCHDOG_ALERT_TIME = 8000; // Alert at 8s
bool emergencyShutdownTriggered = false;
bool wifiDisconnectionAlertSent = false;

// Startup WiFi Check
unsigned long deviceBootTime = 0;
const unsigned long STARTUP_WIFI_TIMEOUT = 10000;  // 10s — more time to connect on boot
bool startupWiFiCheckComplete = false;
bool startupShutdownTriggered = false;

// Starter safety — not used for ignition relay, kept for compatibility
unsigned long starterStartTime = 0;
unsigned long lastStarterAttempt = 0;
bool starterActive = false;
const unsigned long STARTER_TIMEOUT = 3000;
const unsigned long STARTER_COOLDOWN = 5000;

// Security check
bool securitySystemActive = true;
unsigned long lastSecurityCheck = 0;
const unsigned long SECURITY_CHECK_INTERVAL = 1000;  // 1s — was 500ms, reduces CPU pressure

// Automatic engine control
bool autoEngineControl = false;
bool engineStartRequested = false;

// Dashboard button control — separate fast poll from slow autoMode check
bool lastDashboardButtonState = false;
unsigned long lastButtonCheck = 0;
const unsigned long BUTTON_CHECK_INTERVAL = 250;  // 250ms fast button poll — responsive without choking WiFi
unsigned long lastAutoModeCheck = 0;
const unsigned long AUTO_MODE_CHECK_INTERVAL = 5000;  // autoMode only needs checking every 5s

// Device heartbeat
unsigned long lastHeartbeat = 0;
const unsigned long HEARTBEAT_INTERVAL = 3000;  // 3s heartbeat — keeps radio clear for engine command

// Network tracking
unsigned long lastWiFiConnection = 0;
unsigned long lastFirebaseSuccess = 0;
const unsigned long NETWORK_TIMEOUT = 30000;  // 30 seconds without network = auto shutdown
const unsigned long FIREBASE_TIMEOUT = 60000;  // 60 seconds without Firebase = auto shutdown
bool networkSecurityEnabled = true;
bool systemInSecureMode = false;

// ✅ NEW: Real-time monitoring intervals
unsigned long lastRealtimeUpdate = 0;
const unsigned long REALTIME_INTERVAL = 500;  // 500ms — reduced from 250ms to ease HTTP load
unsigned long lastSensorPrint = 0;
const unsigned long SENSOR_PRINT_INTERVAL = 500;  // 500ms sensor readings
unsigned long lastQuickStatus = 0;
const unsigned long QUICK_STATUS_INTERVAL = 1000;  // 1 second quick status

// Anti-theft system & vibration acoustic filtering
bool antiTheftEnabled = false;
bool antiTheftArmed = false;
unsigned long engineOffTime = 0;
unsigned long ARM_DELAY = 10000;                  // 10 seconds grace period after engine off before arming (time to dismount)
unsigned long lastTheftAlert = 0;
const unsigned long THEFT_ALERT_COOLDOWN = 30000; // 30 seconds between SMS/Firebase alerts
bool theftAlertSent = false;
int theftDetectionCount = 0;
int THEFT_DETECTION_REQUIRED = 3;                 // Filter: 3 distinct movement pulses required within window
const unsigned long VIBRATION_DEBOUNCE = 60;       // 60ms debounce between pulses
const unsigned long VIBRATION_WINDOW_MS = 8000;    // 8.0-second moving window (survives Firebase HTTP cycles)
const unsigned long SIREN_SETTLE_MS = 6000;        // 6.0s quiet time after buzzer/HTTP silence command to prevent EMI & acoustic re-trigger
unsigned long lastSirenStopTime = 0;              // Timestamp when buzzer last stopped
unsigned long vibrationWindowStart = 0;
unsigned long lastVibrationTime = 0;

int consecutiveVibrations = 0;

// ── Hardware interrupt for vibration sensor ────────────────────────────────
// The SW-420 spring switch generates rapid pulse transitions on movement.
// The ISR pulse accumulator captures EVERY bounce even during blocking HTTP calls.
volatile int isrPulseCount = 0;
volatile unsigned long lastIsrPulseMicros = 0;
volatile bool sirenActive = false;

void IRAM_ATTR onVibration() {
  if (sirenActive) return; // Ignore buzzer's own mechanical/electrical vibrations while siren is active
  unsigned long nowUs = micros();
  // Filter high-frequency WiFi TX EMI & contact bounce (< 55ms apart) so electrical noise never counts as multiple pulses
  if (nowUs - lastIsrPulseMicros >= 55000UL) {
    isrPulseCount++;
    lastIsrPulseMicros = nowUs;
  }
}

// ── Non-blocking buzzer state machine ─────────────────────────────────────
// Produces a professional police/emergency siren pattern.
//
// SIREN mode — "Wail" pattern (classic police siren):
//   Sweeps smoothly from LOW to HIGH and back, like a real siren.
//   LOW=700Hz, HIGH=1700Hz, sweep takes 800ms each direction.
//
// BEEP mode — short confirmation beeps (arming, engine start feedback)
//
// All timing via millis() — zero delay() in the siren tick.

// ── Simple two-tone police wail — loop-based, zero ISR complexity ─────────
// Alternates between HIGH tone and LOW tone every SIREN_PHASE_MS.
// tone() is called from loop() — completely safe, no ISR, no crash.
// Sounds like a real police/ambulance wail.

// ── FreeRTOS Police Siren & Alert Task (Runs independently on Core 0) ───────
// Decoupled from loop() so HTTP / GSM / delays NEVER freeze or flatline the tone!
// Produces an authentic police mobile alert tone:
//   Phase 1: Police Yelp (fast rising sweeps 700 Hz -> 1800 Hz with sharp cadence)
//   Phase 2: European Hi-Lo Two-Tone ("WEE-WOO", 1650 Hz & 850 Hz)
//   Phase 3: Urgent Staccato Beeps (piercing 10-beep/sec alarm pulses)
// Guaranteed to sound like an urgent police siren on BOTH passive and active buzzers!

enum BuzzerMode { BUZZER_OFF, BUZZER_SIREN };
volatile BuzzerMode buzzerMode = BUZZER_OFF;

unsigned long sirenStartTime = 0;
const unsigned long SIREN_DURATION = 15000; // 15 seconds per trigger
TaskHandle_t sirenTaskHandle = NULL;

void sirenTaskCode(void* pvParameters) {
  for (;;) {
    if (!sirenActive) {
      noTone(buzzerPin);
      digitalWrite(buzzerPin, LOW);
      digitalWrite(lightIndicatorPin, LOW);
      vTaskDelay(pdMS_TO_TICKS(40));
      continue;
    }

    // Auto-stop after SIREN_DURATION
    if (millis() - sirenStartTime >= SIREN_DURATION) {
      noTone(buzzerPin);
      digitalWrite(buzzerPin, LOW);
      digitalWrite(lightIndicatorPin, LOW);
      sirenActive = false;
      buzzerMode = BUZZER_OFF;
      lastSirenStopTime = millis();
      vTaskDelay(pdMS_TO_TICKS(40));
      continue;
    }

    // ── Phase 1: Rapid Police Yelp (4 cycles of fast rising sweeps) ────────
    for (int yelp = 0; yelp < 4 && sirenActive; yelp++) {
      if (millis() - sirenStartTime >= SIREN_DURATION) break;
      digitalWrite(lightIndicatorPin, HIGH);
      // Fast pitch sweep up from 700 to 1800 Hz in ~150ms
      for (int f = 700; f <= 1800 && sirenActive; f += 80) {
        tone(buzzerPin, f);
        vTaskDelay(pdMS_TO_TICKS(11));
      }
      // Sharp gap (gives active buzzers a distinct pulsing beep cadence)
      noTone(buzzerPin);
      digitalWrite(buzzerPin, LOW);
      digitalWrite(lightIndicatorPin, LOW);
      vTaskDelay(pdMS_TO_TICKS(35));
    }

    // ── Phase 2: European Police Hi-Lo Two-Tone ("WEE-WOO", 3 cycles) ──────
    for (int hilo = 0; hilo < 3 && sirenActive; hilo++) {
      if (millis() - sirenStartTime >= SIREN_DURATION) break;
      // High note (1650 Hz, 140ms)
      tone(buzzerPin, 1650);
      digitalWrite(lightIndicatorPin, HIGH);
      vTaskDelay(pdMS_TO_TICKS(140));
      noTone(buzzerPin);
      digitalWrite(buzzerPin, LOW);
      digitalWrite(lightIndicatorPin, LOW);
      vTaskDelay(pdMS_TO_TICKS(20));

      // Low note (850 Hz, 140ms)
      tone(buzzerPin, 850);
      digitalWrite(lightIndicatorPin, HIGH);
      vTaskDelay(pdMS_TO_TICKS(140));
      noTone(buzzerPin);
      digitalWrite(buzzerPin, LOW);
      digitalWrite(lightIndicatorPin, LOW);
      vTaskDelay(pdMS_TO_TICKS(20));
    }

    // ── Phase 3: Urgent Piercing Staccato Beeps (6 rapid alert pulses) ─────
    for (int b = 0; b < 6 && sirenActive; b++) {
      if (millis() - sirenStartTime >= SIREN_DURATION) break;
      tone(buzzerPin, 1950);
      digitalWrite(lightIndicatorPin, HIGH);
      vTaskDelay(pdMS_TO_TICKS(60));
      noTone(buzzerPin);
      digitalWrite(buzzerPin, LOW);
      digitalWrite(lightIndicatorPin, LOW);
      vTaskDelay(pdMS_TO_TICKS(35));
    }
  }
}

// Tick siren — called from loop(), siren runs independently on Core 0
void tickSiren() {
  // Handled asynchronously by dedicated FreeRTOS siren task on Core 0
}

// GSM status & non-blocking state machine declarations
bool gsmReady = false;
enum GsmInitState {
  GSM_IDLE,
  GSM_FLUSH,
  GSM_AT_SEND,
  GSM_AT_WAIT,
  GSM_SETUP_ECHO,
  GSM_SETUP_CMGF,
  GSM_DONE
};
GsmInitState gsmInitState   = GSM_IDLE;
int          gsmAttempt     = 0;
unsigned long gsmStateTimer = 0;

// Firebase paths
const String crashPath  = "/helmet_public/" + userUID + "/crashes.json?auth=" + firebaseAuth;
const String buttonPath = "/" + userUID + "/engineControl/startButton.json?auth=" + firebaseAuth;
const String livePath   = "/helmet_public/" + userUID + "/live.json?auth=" + firebaseAuth;
const String alcoholPath = "/helmet_public/" + userUID + "/alcohol/status.json?auth=" + firebaseAuth;

// ── Siren helpers ─────────────────────────────────────────────────────────
void startSiren() {
  if (sirenActive) return; // Prevent acoustic feedback loop from resetting siren timer!
  buzzerMode     = BUZZER_SIREN;
  sirenStartTime = millis();
  sirenActive    = true;
  Serial.println("[SIREN] 🚨 Police mobile siren & alert tone started!");
}

void stopSiren() {
  buzzerMode        = BUZZER_OFF;
  sirenActive       = false;
  lastSirenStopTime = millis();
  noTone(buzzerPin);
  digitalWrite(buzzerPin, LOW);
  digitalWrite(lightIndicatorPin, LOW);
  Serial.println("[SIREN] Stopped");
}

// Short pleasant double-chirp — used for confirmations (arming, blocked start)
// Two quick rising tones: 1000Hz → 1400Hz, 80ms each. Non-blocking via tone duration.
void playConfirmBeep() {
  tone(buzzerPin, 1000); delay(80);
  tone(buzzerPin, 1400); delay(80);
  noTone(buzzerPin);
  // Prevent the confirmation beep's own acoustic vibration from triggering the SW-420 vibration sensor!
  lastSirenStopTime = millis();
  noInterrupts();
  isrPulseCount = 0;
  interrupts();
  consecutiveVibrations = 0;
}

void playWarningBeep(int count) {
  int freqs[] = {1400, 1200, 1000, 800};
  for (int i = 0; i < count && i < 4; i++) {
    tone(buzzerPin, freqs[i]); delay(120);
    noTone(buzzerPin);         delay(60);
  }
  lastSirenStopTime = millis();
  noInterrupts();
  isrPulseCount = 0;
  interrupts();
  consecutiveVibrations = 0;
}

// Forward declarations — security system
void checkComprehensiveSecurity();
void triggerSecurityShutdown(String reason);
void logSecurityEventToFirebase(String eventType);
void printSecurityStatus();
void printSystemStatus();
void checkWiFiWatchdog();
void checkHelmetConnection();
void forceHelmetStatusOff();
// Engine / relay
void startEngine();
void stopEngine();
void checkStarterTimeout();
bool checkMPU6050Health();
bool recoverMPU6050();
void calibrateMPU6050Baseline();
void triggerCrashShutdown(float impact, float roll);
void sendCrashToFirebase(float impact, float roll);
void sendLiveToFirebase();
void connectToWiFi();
bool sendMotorcycleHeartbeat(bool isActive);
// Trip
void startTrip();
void endTrip();
void updateTripData();
void saveTripToFirebase();
float calculateDistance(double lat1, double lng1, double lat2, double lng2);
// Alcohol / security
void checkAlcoholStatus();
void triggerAlcoholShutdown();
// Anti-theft
void triggerTheftAlert();
void logTheftToFirebase(String location);
// GSM
void initializeGSM();
void tickGSMInit();
// Dashboard button
void handleDashboardButton();
void checkDashboardButton();
void checkAutoMode();
void clearDashboardButton();
// SMS
String sendATCommand(const String &cmd, const char* expected, unsigned long timeoutMs);
String normalizePhoneNumber(String phone);
String sanitizeSmsAscii(const String &msg);
void printGSMStatus();
bool sendSMS(String phoneNumber, String message);
void sendSMSToAllContacts(String message, String alertType);
// Buzzer helpers
void playConfirmBeep();
void playWarningBeep(int count);
// GSM
void tickGSMInit();

void setup() {
  Serial.begin(115200);
  delay(100);
  
  // ✅ SECURITY: Record boot time for startup WiFi check
  deviceBootTime = millis();
  
  Serial.println("\r\n╔════════════════════════════════════════╗");
  Serial.println("║   MOTORCYCLE MODULE - FIXED VERSION    ║");
  Serial.println("╠════════════════════════════════════════╣");
  Serial.println("║ ⚡ 1s heartbeat                        ║");
  Serial.println("║ ✅ Dashboard synchronized              ║");
  Serial.println("║ ✅ All features enabled                ║");
  Serial.println("║ � Fast engine control (50ms/300ms)   ║");
  Serial.println("║ 🔒 Balanced security (10-15s timeouts)║");
  Serial.println("║ 🛡️ Enhanced vibration detection       ║");
  Serial.println("║ 🚨 WiFi watchdog with alerts          ║");
  Serial.println("╚════════════════════════════════════════╝\r\n");

  // Initialize MPU6050 with EMI-resistant 100kHz I2C clock & timeout protection
  Wire.begin(21, 22);
  Wire.setClock(100000);
  Wire.setTimeOut(50);
  while (!mpu.begin(0x68)) {
    if (mpu.begin(0x69)) {
      mpuI2cAddr = 0x69;
      break;
    }
    Serial.println("[ERROR] Failed to find MPU6050 chip. Retrying in 2s...");
    delay(2000);
  }
  Serial.printf("[SUCCESS] MPU6050 initialized at 0x%02X (100kHz I2C).\r\n", mpuI2cAddr);

  mpu.setAccelerometerRange(MPU6050_RANGE_16_G);
  mpu.setGyroRange(MPU6050_RANGE_2000_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  delay(100);
  calibrateMPU6050Baseline();

  // Initialize GPS — 2048-byte RX buffer prevents NMEA sentence truncation during HTTP calls
  gpsSerial.setRxBufferSize(2048);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);
  Serial.println("[SETUP] GPS Serial started on RX:16, TX:17 (2048B RX buffer)");
  // Flush any GPS startup garbage
  delay(100);
  while (gpsSerial.available()) gpsSerial.read();

  // Initialize GSM
  gsmSerial.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);
  Serial.println("[SETUP] GSM Serial started on RX:4, TX:5");
  initializeGSM();

  // Initialize pins — correct order: pinMode THEN tone/noTone
  pinMode(relayPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(lightIndicatorPin, OUTPUT);
  // SW-420 module has an onboard LM393 comparator (active-HIGH on vibration, LOW at rest)
  pinMode(vibrationSensorPin, INPUT);

  // Set initial pin states
  digitalWrite(relayPin, RELAY_ENGINE_OFF);  // Relay OFF (ignition cut)
  noTone(buzzerPin);                  // Buzzer silent
  digitalWrite(buzzerPin, LOW);
  digitalWrite(lightIndicatorPin, LOW);

  // Start background FreeRTOS Siren Task on Core 0
  xTaskCreatePinnedToCore(
    sirenTaskCode,
    "SirenTask",
    3072,
    NULL,
    1,
    &sirenTaskHandle,
    0
  );
  Serial.println("[SETUP] ✓ Background Siren Task started on Core 0");

  // Hardware interrupt for vibration sensor (RISING catches LOW->HIGH vibration transitions without double-counting)
  attachInterrupt(digitalPinToInterrupt(vibrationSensorPin), onVibration, RISING);

  // Startup beep — confirms buzzer is working
  tone(buzzerPin, 1200, 150); delay(200);
  tone(buzzerPin, 1600, 150); delay(200);
  noTone(buzzerPin);

  delay(100);
  Serial.println("\r\n[SETUP] ═══════════════════════════════════");
  Serial.println("[SETUP] SINGLE RELAY on starter switch");
  Serial.printf("[SETUP] GPIO %d: Relay = %s\r\n", relayPin, (digitalRead(relayPin) == RELAY_ENGINE_ON) ? "ON (RUN)" : "OFF (CUT)");
  Serial.println("[SETUP] ═══════════════════════════════════\r\n");

  connectToWiFi();
  
  // Send initial heartbeat
  sendMotorcycleHeartbeat(true);
  lastHeartbeat = millis();

  // ✅ VIBRATION SENSOR: Baseline verification with diagnostic
  delay(300);  // Let pin stabilize
  int baselineReading = digitalRead(vibrationSensorPin);
  Serial.printf("\r\n[VIBRATION] 🔍 Sensor diagnostic on GPIO %d:\r\n", vibrationSensorPin);
  Serial.printf("[VIBRATION] Baseline level: %s (Resting state)\r\n", baselineReading ? "HIGH" : "LOW");
  Serial.println("[VIBRATION] Note: SW-420 triggers on dynamic vibration pulses (CHANGE interrupt).");
  Serial.println("[VIBRATION] ✅ Vibration monitoring active — armed automatically when engine is stopped.");

  Serial.println("\r\n📋 SERIAL COMMANDS:");
  Serial.println("   START ENGINE / STOP ENGINE");
  Serial.println("   ARM THEFT / DISARM THEFT");
  Serial.println("   SECURITY ON / SECURITY OFF");
  Serial.println("   SECURITY STATUS");
  Serial.println("   TEST VIBRATION");
  Serial.println("   MONITOR (10s real-time data)");
  Serial.println("   STATUS");
  Serial.println("   (SMS alerts are automatic — sent to Firebase emergency contacts)\r\n");
}

void loop() {
  // ── PRIORITY #0: Tick the siren (two-tone wail, loop-safe) ───────────────
  tickSiren();

  // ── PRIORITY #1: Vibration detection (Interrupt Pulse Accumulator + Settle Suppression) ───
  unsigned long now = millis();

  // Atomically grab pulses captured by hardware interrupt
  int newPulses = 0;
  if (isrPulseCount > 0) {
    noInterrupts();
    newPulses = isrPulseCount;
    isrPulseCount = 0;
    interrupts();
  }

  // Siren suppression: ignore buzzer's own acoustic vibrations & chassis ringing
  bool sirenSuppressed = sirenActive || (now - lastSirenStopTime < SIREN_SETTLE_MS);

  // Expire sliding window if inactive
  if (consecutiveVibrations > 0 && (now - vibrationWindowStart > VIBRATION_WINDOW_MS)) {
    consecutiveVibrations = 0;
  }

  // Track physical micro-motion on MPU6050 to cross-verify SW-420 vibration pulses and reject WiFi EMI / floating pin noise
  static float baselineParkAccel = 9.80;
  static float baselineParkRoll  = 0.0;
  static float baselineParkPitch = 0.0;
  static unsigned long lastPhysicalMotionTime = 0;
  if (MPU6050_ENABLED) {
    float accelDelta = abs(currentTotalAccel - baselineParkAccel);
    float tiltDelta  = abs(currentRoll - baselineParkRoll) + abs(currentPitch - baselineParkPitch);
    // Any tap, bump, or movement of the motorcycle shifts accel by >= 0.18 m/s² or tilt by >= 0.35°
    if (accelDelta >= 0.18 || tiltDelta >= 0.35) {
      lastPhysicalMotionTime = now;
    }
    // Slowly adapt parked baseline
    baselineParkAccel = baselineParkAccel * 0.92 + currentTotalAccel * 0.08;
    baselineParkRoll  = baselineParkRoll  * 0.92 + currentRoll  * 0.08;
    baselineParkPitch = baselineParkPitch * 0.92 + currentPitch * 0.08;
  }
  bool hasPhysicalMotion = (!MPU6050_ENABLED) || (now - lastPhysicalMotionTime <= 2500);

  // Active ONLY when:
  // 1. Engine is STOPPED
  // 2. Anti-theft is ARMED
  // 3. Siren is NOT sounding & settle period has elapsed
  if (!engineRunning && antiTheftArmed) {
    if (sirenSuppressed) {
      // Discard any pulses caused by buzzer sound vibration, acoustic settling, or HTTP command clear
      newPulses = 0;
      consecutiveVibrations = 0;
      noInterrupts();
      isrPulseCount = 0;
      interrupts();
    } else if (newPulses > 0) {
      // ISR already enforces 55ms rising-edge debounce + siren suppression + INPUT mode (no pullup EMI).
      // Allow all genuine debounced SW-420 pulses to accumulate so moving the sensor triggers immediately!
      if (consecutiveVibrations == 0) {
        vibrationWindowStart = now;
      }
      consecutiveVibrations += newPulses;
      lastVibrationTime = now;

      Serial.printf("[ANTI-THEFT] 🔔 Movement detected: +%d pulse(s) | Window total: %d/%d (window: %lu ms)%s\r\n",
                    newPulses, consecutiveVibrations, THEFT_DETECTION_REQUIRED, now - vibrationWindowStart,
                    hasPhysicalMotion ? " [MPU confirmed]" : "");

      if (consecutiveVibrations >= THEFT_DETECTION_REQUIRED) {
        Serial.printf("\r\n🚨🚨🚨 [ANTI-THEFT] THEFT DETECTED (%d pulses on GPIO %d)! SOUNDING BUZZER & DISPATCHING GSM SMS... 🚨🚨🚨\r\n",
                      consecutiveVibrations, vibrationSensorPin);

        consecutiveVibrations = 0;  // Reset counter
        startSiren();

        // Dispatch SMS via GSM module to emergency contacts and log to Firebase
        if (now - lastTheftAlert >= THEFT_ALERT_COOLDOWN) {
          Serial.println("[ANTI-THEFT] 📱 Dispatching GSM SMS to emergency contact + Firebase alert...");
          triggerTheftAlert();
          lastTheftAlert = now;
          theftAlertSent = true;
        } else {
          Serial.printf("[ANTI-THEFT] Alert cooldown active (%lu s remaining)\r\n",
                        (THEFT_ALERT_COOLDOWN - (now - lastTheftAlert)) / 1000);
        }
      }
    }
  } else if (!engineRunning && !antiTheftArmed && newPulses > 0) {
    // Grace period before arming: Show user in real-time that sensor IS reading data!
    unsigned long graceRemaining = (millis() - engineOffTime < ARM_DELAY) ? (ARM_DELAY - (millis() - engineOffTime)) / 1000 : 0;
    Serial.printf("[VIBRATION SENSOR] 🔍 Movement pulse detected: +%d on GPIO %d (System arming in %lu s)\r\n",
                  newPulses, vibrationSensorPin, graceRemaining);
  } else if (engineRunning && newPulses > 0) {
    // Discard pulses when riding
    consecutiveVibrations = 0;
  }

  // ── WiFi auto-reconnect (non-blocking) ────────────────────────────────────
  {
    static unsigned long lastReconnectAttempt = 0;
    if (WiFi.status() != WL_CONNECTED && millis() - lastReconnectAttempt >= 5000) {
      lastReconnectAttempt = millis();
      Serial.println("[WIFI] Disconnected — attempting reconnect...");
      WiFi.reconnect();
    }
    // Always keep lastWiFiConnected fresh when connected
    if (WiFi.status() == WL_CONNECTED) {
      lastWiFiConnected = millis();
    }
  }

  // ✅ PRIORITY #0: WiFi Watchdog
  checkWiFiWatchdog();

  // ✅ Security monitoring (every 1s)
  if (millis() - lastSecurityCheck >= SECURITY_CHECK_INTERVAL) {
    checkComprehensiveSecurity();
    lastSecurityCheck = millis();
  }

  // ── GPS: read ALL available bytes every loop — don't limit to one char ──────
  // Reading more bytes per iteration ensures full NMEA sentences are parsed
  // before the next loop cycle, giving faster fix acquisition.
  // ── GPS: drain serial buffer continuously so no bytes or NMEA sentences are lost ──
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }
  if (millis() - lastGPSUpdate >= GPS_UPDATE_INTERVAL) {
    if (!engineRunning) {
      currentSpeed = 0.0;
    } else if (gps.speed.isValid() && gps.speed.age() < 2500) {
      float rawSpeed = gps.speed.kmph();
      if (rawSpeed > 220.0) rawSpeed = currentSpeed; // Reject impossible NMEA spike
      // Smart hysteresis deadband: 1.5 kph from rest to block parked drift, 0.5 kph while moving
      float deadband = (currentSpeed < 2.0) ? 1.5 : 0.5;
      if (rawSpeed < deadband) {
        currentSpeed = (currentSpeed < 4.0) ? 0.0 : (currentSpeed * 0.35);
        if (currentSpeed < 1.0) currentSpeed = 0.0;
      } else if (currentSpeed < 0.5) {
        currentSpeed = rawSpeed;
      } else {
        // Adaptive zero-lag EMA: fast 0.80 response during accel/braking, 0.60 at steady cruise
        float alpha = (fabs(rawSpeed - currentSpeed) >= 4.0) ? 0.80 : 0.60;
        currentSpeed = alpha * rawSpeed + (1.0 - alpha) * currentSpeed;
      }
    } else if (gps.speed.age() >= 3000) {
      currentSpeed = 0.0;
    }
    // Debug GPS status every 5 seconds
    static unsigned long lastGPSDebug = 0;
    if (millis() - lastGPSDebug >= 5000) {
      Serial.printf("[GPS] Fix:%s | Sats:%d | Lat:%.6f | Lng:%.6f | Speed:%.1f kph | Chars:%lu | ChecksumOK:%lu | Fail:%lu\r\n",
                    gps.location.isValid() ? "YES ✅" : "NO",
                    gps.satellites.isValid() ? (int)gps.satellites.value() : 0,
                    gps.location.isValid() ? gps.location.lat() : 0.0,
                    gps.location.isValid() ? gps.location.lng() : 0.0,
                    currentSpeed,
                    gps.charsProcessed(),
                    gps.passedChecksum(),
                    gps.failedChecksum());
      if (gps.charsProcessed() < 10) {
        Serial.println("[GPS] ⚠️ No data from GPS — check wiring on RX:16 TX:17");
      }
      lastGPSDebug = millis();
    }
    lastGPSUpdate = millis();
  }

  // Trip tracking
  updateTripData();

  // Heartbeat every HEARTBEAT_INTERVAL
  if (millis() - lastHeartbeat >= HEARTBEAT_INTERVAL) {
    bool heartbeatSent = sendMotorcycleHeartbeat(true);
    if (heartbeatSent) {
      lastFirebaseSuccess = millis();
      lastWiFiConnected   = millis();
    }
    lastHeartbeat = millis();
  }

  handleDashboardButton();

  // Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\r\n');
    cmd.trim();
    cmd.toUpperCase();
    
    if (cmd == "START ENGINE") {
      startEngine();
    }
    else if (cmd == "STOP ENGINE") {
      stopEngine();
    }
    else if (cmd == "ARM THEFT") {
      antiTheftArmed = true;
      antiTheftEnabled = true;
      Serial.println("✅ Anti-theft ARMED!");
    }
    else if (cmd == "DISARM THEFT") {
      antiTheftArmed = false;
      antiTheftEnabled = false;
      theftDetectionCount = 0;
      Serial.println("✅ Anti-theft DISARMED!");
    }
    else if (cmd == "STATUS") {
      printSystemStatus();
    }
    else if (cmd == "CRASH") {
      triggerCrashShutdown(20.0, 45.0);
    }
    else if (cmd == "CALIBRATE MPU" || cmd == "ZERO MPU") {
      calibrateMPU6050Baseline();
    }
    else if (cmd == "GSM STATUS") {
      printGSMStatus();
    }
    else if (cmd == "TEST SMS") {
      printGSMStatus();
      sendSMSToAllContacts("VIGILERT TEST SMS: GSM module is working properly.", "test");
    }
    else if (cmd == "SECURITY ON") {
      securitySystemActive = true;
      Serial.println("✅ Comprehensive security ENABLED!");
      Serial.println("🔒 5-second timeout protection active");
    }
    else if (cmd == "SECURITY OFF") {
      securitySystemActive = false;
      systemInSecureMode = false;
      Serial.println("⚠️ Comprehensive security DISABLED!");
      Serial.println("⚠️ WARNING: Vehicle is now vulnerable to theft!");
    }
    else if (cmd == "SECURITY STATUS") {
      printSecurityStatus();
    }
    else if (cmd.startsWith("SET THRESHOLD") || cmd.startsWith("SET SENSITIVITY")) {
      int val = cmd.substring(cmd.lastIndexOf(' ') + 1).toInt();
      if (val > 0 && val <= 50) {
        THEFT_DETECTION_REQUIRED = val;
        Serial.printf("✅ Vibration threshold set to %d pulses (window: %lu ms)\r\n",
                      THEFT_DETECTION_REQUIRED, VIBRATION_WINDOW_MS);
      } else {
        Serial.println("❌ Invalid threshold. Use 1 to 50 (e.g., SET THRESHOLD 5)");
      }
    }
    else if (cmd == "TEST BUZZER") {
      Serial.println("🔊 Testing Police Siren for 3 seconds...");
      startSiren();
      delay(3000);
      stopSiren();
      Serial.println("✅ Buzzer test complete!");
    }
    else if (cmd == "STOP SIREN") {
      stopSiren();
      Serial.println("✅ Siren stopped manually!");
    }
    else if (cmd == "TEST VIBRATION") {
      Serial.println("\r\n🧪 TESTING VIBRATION SENSOR (GPIO 15)...");
      Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
      Serial.printf("📍 Current pin level: %s\r\n", digitalRead(vibrationSensorPin) ? "HIGH" : "LOW");
      Serial.printf("🛡️ Anti-theft status: %s\r\n", antiTheftArmed ? "ARMED" : "DISARMED");
      Serial.println("👉 TAP, SHAKE, or MOVE the vibration sensor NOW (monitoring for 4 seconds)...");
      
      int detectedPulses = 0;
      unsigned long testStart = millis();
      isrPulseCount = 0;
      while (millis() - testStart < 4000) {
        if (isrPulseCount > 0) {
          noInterrupts();
          int p = isrPulseCount;
          isrPulseCount = 0;
          interrupts();
          detectedPulses += p;
          Serial.printf("  ⚡ PULSE DETECTED: +%d pulse(s) (Total: %d) | Pin: %s\r\n", 
                        p, detectedPulses, digitalRead(vibrationSensorPin) ? "HIGH" : "LOW");
        }
        delay(10);
      }
      
      Serial.printf("\r\n📊 TEST RESULT: %d total pulses detected in 4 seconds!\r\n", detectedPulses);
      if (detectedPulses > 0) {
        Serial.println("✅ SENSOR IS FULLY WORKING AND DETECTING MOVEMENT!");
      } else {
        Serial.println("⚠️ NO PULSES DETECTED! Check sensor wiring or adjust the blue potentiometer screw on the SW-420 module.");
      }
      Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\r\n");
    }
    else if (cmd == "TEST GPS") {
      Serial.println("\r\n🛰️ TESTING GPS MODULE (RX: GPIO 16, TX: GPIO 17) FOR 5 SECONDS...");
      Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
      unsigned long startChars = gps.charsProcessed();
      unsigned long tStart = millis();
      String lineBuf = "";
      int linesPrinted = 0;
      while (millis() - tStart < 5000) {
        while (gpsSerial.available() > 0) {
          char c = gpsSerial.read();
          gps.encode(c);
          if (c == '\n') {
            lineBuf.trim();
            if (lineBuf.startsWith("$") && linesPrinted < 8) {
              Serial.println("  [NMEA] " + lineBuf);
              linesPrinted++;
            }
            lineBuf = "";
          } else if (c != '\r' && lineBuf.length() < 110) {
            lineBuf += c;
          }
        }
        delay(5);
      }
      unsigned long newChars = gps.charsProcessed() - startChars;
      Serial.printf("\r\n📊 Chars received in 5s: %lu | Checksum OK: %lu | Fail: %lu\r\n",
                    newChars, gps.passedChecksum(), gps.failedChecksum());
      Serial.printf("🛰️ Satellites in view : %d\r\n", gps.satellites.isValid() ? (int)gps.satellites.value() : 0);
      if (gps.location.isValid()) {
        Serial.printf("✅ GPS FIX LOCKED! Lat: %.6f, Lng: %.6f\r\n", gps.location.lat(), gps.location.lng());
      } else if (newChars > 0) {
        Serial.println("🟡 GPS HARDWARE IS WORKING (receiving NMEA sentences), waiting for satellite lock.");
        Serial.println("💡 Place the GPS antenna OUTSIDE with a clear view of the sky for 1-2 minutes.");
      } else {
        Serial.println("🔴 0 bytes received on GPIO 16! Check GPS VCC, GND, and TX->GPIO 16 wiring.");
      }
      Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\r\n");
    }
    else if (cmd == "TEST GSM") {
      Serial.println("\r\n📱 TESTING GSM MODULE (RX: GPIO 4, TX: GPIO 5)...");
      Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
      int pins[2][2] = { {GSM_RX, GSM_TX}, {GSM_TX, GSM_RX} };
      bool found = false;
      for (int p = 0; p < 2 && !found; p++) {
        Serial.printf("  Trying RX=GPIO %d, TX=GPIO %d @ 9600 baud...\r\n", pins[p][0], pins[p][1]);
        gsmSerial.end();
        delay(80);
        gsmSerial.begin(9600, SERIAL_8N1, pins[p][0], pins[p][1]);
        delay(200);
        while (gsmSerial.available()) gsmSerial.read();
        gsmSerial.println("AT");
        unsigned long t0 = millis();
        String r = "";
        while (millis() - t0 < 1000) {
          while (gsmSerial.available()) r += (char)gsmSerial.read();
          if (r.indexOf("OK") != -1) break;
          delay(10);
        }
        if (r.indexOf("OK") != -1) {
          found = true;
          gsmReady = true;
          gsmInitState = GSM_DONE;
          Serial.printf("  ✅ GSM RESPONDED 'OK' on RX=GPIO %d, TX=GPIO %d!\r\n", pins[p][0], pins[p][1]);
          gsmSerial.println("AT+CSQ");
          delay(400);
          String csq = "";
          while (gsmSerial.available()) csq += (char)gsmSerial.read();
          csq.trim();
          Serial.println("  📶 Signal (AT+CSQ): " + csq);
          gsmSerial.println("AT+CPIN?");
          delay(400);
          String cpin = "";
          while (gsmSerial.available()) cpin += (char)gsmSerial.read();
          cpin.trim();
          Serial.println("  💳 SIM Status (AT+CPIN?): " + cpin);
        }
      }
      if (!found) {
        gsmSerial.end();
        gsmSerial.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);
        Serial.println("  ❌ No response from GSM on GPIO 4/5.");
        Serial.println("  💡 Check SIM800L power (3.7V-4.2V 2A), common GND, and TX->GPIO 4 / RX->GPIO 5.");
      }
      Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\r\n");
    }
    else if (cmd == "MONITOR") {
      Serial.println("📊 REAL-TIME MONITORING MODE (10 seconds)");
      Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
      
      unsigned long monitorStart = millis();
      while (millis() - monitorStart < 10000) {  // 10 seconds
        // Read all sensors
        float totalAccel = 0.0;
        float roll = 0.0;
        
        if (MPU6050_ENABLED) {
          mpu.getEvent(&accel, &gyro, &temp);
          totalAccel = sqrt(accel.acceleration.x * accel.acceleration.x +
                           accel.acceleration.y * accel.acceleration.y +
                           accel.acceleration.z * accel.acceleration.z);
          roll = atan2(accel.acceleration.y, accel.acceleration.z) * 180.0 / PI;
        } else {
          totalAccel = 9.8;  // Simulate normal gravity
          roll = 0.0;        // Simulate level position
        }
        
        int vibration = digitalRead(vibrationSensorPin);
        
        Serial.printf("[LIVE] Accel:%.1fg Roll:%.1f° Vib:%d Speed:%.1fkph WiFi:%s %s\r\n",
                      totalAccel, roll, vibration, currentSpeed,
                      WiFi.status() == WL_CONNECTED ? "OK" : "FAIL",
                      MPU6050_ENABLED ? "" : "(MPU6050 BYPASSED)");
        
        delay(200);  // 5 times per second
      }
      Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
      Serial.println("📊 MONITORING COMPLETE");
    }
  }

  // ── MPU6050 Periodic Read & Crash Detection (50ms interval = 20Hz) ─────────
  // Includes hardware register health check, brownout auto-recovery, mounting baseline
  // calibration, stationary deadband, and 3-sample confirmation to eliminate false readings.
  static unsigned long lastMPUSampleTime = 0;
  static int consecutiveTiltCrashCount = 0;
  static int consecutiveUprightCount = 0;
  static float prevRawAx = 0.0, prevRawAy = 0.0, prevRawAz = 0.0;
  static int frozenBadSampleCount = 0;

  if (millis() - lastMPUSampleTime >= 50) {
    lastMPUSampleTime = millis();
    bool mpuReadingValid = false;

    if (MPU6050_ENABLED) {
      // 1. Verify MPU6050 is awake (not in SLEEP mode) and still configured for ±16g
      //    (Protects against brownout/EMI resets that cause frozen 4.26g / 103.6° readings!)
      if (!checkMPU6050Health()) {
        consecutiveTiltCrashCount = 0;
        currentTotalAccel = 9.80665;
        currentRoll = 0.0;
        currentPitch = 0.0;
        currentLeanAngle = 0.0;
        if (millis() - lastMpuRecoverAttempt >= 1500) {
          lastMpuRecoverAttempt = millis();
          recoverMPU6050();
        }
      } else {
        bool mpuSuccess = mpu.getEvent(&accel, &gyro, &temp);
        float ax = accel.acceleration.x;
        float ay = accel.acceleration.y;
        float az = accel.acceleration.z;
        float measuredAccel = sqrt(ax * ax + ay * ay + az * az);
        float gyroMag = sqrt(gyro.gyro.x * gyro.gyro.x + gyro.gyro.y * gyro.gyro.y + gyro.gyro.z * gyro.gyro.z);

        // 2. Detect frozen corrupted I2C registers (identical non-1g accel stuck across samples)
        bool isIdenticalSample = (fabs(ax - prevRawAx) < 0.0005f &&
                                  fabs(ay - prevRawAy) < 0.0005f &&
                                  fabs(az - prevRawAz) < 0.0005f);
        prevRawAx = ax; prevRawAy = ay; prevRawAz = az;

        bool isImpossibleStaticAccel = (measuredAccel > 13.5f || measuredAccel < 6.0f) && (gyroMag < 0.05f);
        if (isIdenticalSample && isImpossibleStaticAccel) {
          frozenBadSampleCount++;
        } else {
          frozenBadSampleCount = 0;
        }

        if (frozenBadSampleCount >= 6) {
          Serial.println("[MPU6050] ⚠️ Frozen corrupted I2C reading detected — auto-recovering sensor...");
          frozenBadSampleCount = 0;
          consecutiveTiltCrashCount = 0;
          currentTotalAccel = 9.80665;
          currentRoll = 0.0;
          currentPitch = 0.0;
          currentLeanAngle = 0.0;
          if (millis() - lastMpuRecoverAttempt >= 1500) {
            lastMpuRecoverAttempt = millis();
            recoverMPU6050();
          }
        } else if (mpuSuccess && !isnan(measuredAccel) && measuredAccel >= 3.0f && measuredAccel <= 160.0f) {
          mpuReadingValid = true;

          // Normalize gravity magnitude relative to calibrated resting gravity (removes chip bias)
          float normAccel = measuredAccel * (9.80665f / (mpuBaseGravity > 5.0f ? mpuBaseGravity : 9.80665f));

          // Compute mounting-independent 3D lean angle relative to calibrated resting upright vector
          float rawLean = 0.0f;
          if (mpuCalibrated) {
            float ux = ax / measuredAccel;
            float uy = ay / measuredAccel;
            float uz = az / measuredAccel;
            float dot = ux * mpuBaseUx + uy * mpuBaseUy + uz * mpuBaseUz;
            if (dot > 1.0f) dot = 1.0f;
            if (dot < -1.0f) dot = -1.0f;
            rawLean = acos(dot) * 180.0f / PI;
          } else {
            float r0 = atan2(ay, az) * 180.0f / PI;
            float p0 = atan2(-ax, sqrt(ay * ay + az * az)) * 180.0f / PI;
            rawLean = max(fabs(r0), fabs(p0));
          }

          float rawRoll  = (atan2(ay, az) * 180.0f / PI) - mpuBaseRoll;
          float rawPitch = (atan2(-ax, sqrt(ay * ay + az * az)) * 180.0f / PI) - mpuBasePitch;
          // Wrap Roll/Pitch cleanly into [-180, 180]
          while (rawRoll > 180.0f) rawRoll -= 360.0f;
          while (rawRoll < -180.0f) rawRoll += 360.0f;
          while (rawPitch > 180.0f) rawPitch -= 360.0f;
          while (rawPitch < -180.0f) rawPitch += 360.0f;

          // Fast adaptive response: adopt large tilt changes immediately (zero multi-loop HTTP lag!),
          // and lightly smooth small steady-state jitter
          if (fabs(rawLean - currentLeanAngle) >= 4.0f) {
            currentLeanAngle = rawLean;
            currentRoll      = rawRoll;
            currentPitch     = rawPitch;
          } else {
            currentLeanAngle = currentLeanAngle * 0.40f + rawLean  * 0.60f;
            currentRoll      = currentRoll      * 0.40f + rawRoll  * 0.60f;
            currentPitch     = currentPitch     * 0.40f + rawPitch * 0.60f;
          }
          currentTotalAccel = (fabs(normAccel - currentTotalAccel) >= 3.0f)
            ? normAccel
            : (currentTotalAccel * 0.40f + normAccel * 0.60f);

          // Stationary deadband: when module is resting flat & not rotating, hold clean 0.0° and 1.00g
          if (gyroMag < 0.12f) {
            if (currentLeanAngle < 2.5f) {
              currentLeanAngle = 0.0f;
              currentRoll = 0.0f;
              currentPitch = 0.0f;
            }
            if (currentTotalAccel >= 8.8f && currentTotalAccel <= 10.8f) {
              currentTotalAccel = 9.80665f;
            }
          }
        }
      }
    } else {
      currentTotalAccel = 9.80665f;
      currentRoll = 0.0f;
      currentPitch = 0.0f;
      currentLeanAngle = 0.0f;
    }

    // ── Crash Detection Logic: Based on 3D Lean Angle >= 40.0° (any side) or Impact >= 3.0g ──
    // Performs fast 50ms inline 2-sample verification right here so HTTP loop duration NEVER delays detection!
    float totalG = currentTotalAccel / 9.80665f;
    bool isImpactCrash = (mpuReadingValid && (currentTotalAccel >= ACCEL_THRESHOLD || totalG >= 3.0f));
    bool isLeanCrash   = (mpuReadingValid && currentLeanAngle >= 40.0f && currentTotalAccel >= 3.5f);

    if (MPU6050_ENABLED && (isImpactCrash || isLeanCrash) && !crashDetected) {
      unsigned long timeSinceLastCrash = millis() - lastCrashTime;
      if (timeSinceLastCrash >= CRASH_COOLDOWN) {
        // Inline 50ms glitch-proof burst verify (2 extra healthy I2C reads 25ms apart)
        int confirmedChecks = 1;
        for (int c = 0; c < 2; c++) {
          delay(25);
          if (!checkMPU6050Health()) break;
          sensors_event_t ca, cg, ct;
          if (!mpu.getEvent(&ca, &cg, &ct)) break;
          float cmag = sqrt(ca.acceleration.x * ca.acceleration.x +
                            ca.acceleration.y * ca.acceleration.y +
                            ca.acceleration.z * ca.acceleration.z);
          if (isnan(cmag) || cmag < 3.5f || cmag > 160.0f) break;
          float cNormAccel = cmag * (9.80665f / (mpuBaseGravity > 5.0f ? mpuBaseGravity : 9.80665f));
          float cLean = 0.0f;
          if (mpuCalibrated) {
            float cdot = (ca.acceleration.x / cmag) * mpuBaseUx +
                         (ca.acceleration.y / cmag) * mpuBaseUy +
                         (ca.acceleration.z / cmag) * mpuBaseUz;
            if (cdot > 1.0f) cdot = 1.0f;
            if (cdot < -1.0f) cdot = -1.0f;
            cLean = acos(cdot) * 180.0f / PI;
          } else {
            float cr = atan2(ca.acceleration.y, ca.acceleration.z) * 180.0f / PI;
            float cp = atan2(-ca.acceleration.x, sqrt(ca.acceleration.y * ca.acceleration.y + ca.acceleration.z * ca.acceleration.z)) * 180.0f / PI;
            cLean = max(fabs(cr), fabs(cp));
          }
          if (cLean >= 40.0f || cNormAccel >= ACCEL_THRESHOLD || (cNormAccel / 9.80665f) >= 3.0f) {
            confirmedChecks++;
            currentLeanAngle = cLean;
            currentTotalAccel = cNormAccel;
            totalG = cNormAccel / 9.80665f;
          }
        }

        if (confirmedChecks >= 3) {
          Serial.printf("\r\n[CRASH] 🚨 DETECTED! Lean: %.1f° (>= 40.0° limit) | Accel: %.2fg (%.1f m/s²) | Engine: %s\r\n",
                        currentLeanAngle, totalG, currentTotalAccel,
                        engineRunning ? "RUNNING" : "STOPPED");
          triggerCrashShutdown(totalG, currentLeanAngle);
          consecutiveTiltCrashCount = 0;
        }
      }
    }

    // Auto-restore when vehicle is upright and stable (keep crashDetected latched for at least 15s so dashboard always displays the Crash Alert!)
    if (crashDetected && MPU6050_ENABLED && (millis() - lastCrashTime >= 15000)) {
      bool isUpright = (currentLeanAngle < 25.0 && currentTotalAccel >= 6.0 && currentTotalAccel <= 14.0);
      if (isUpright) {
        consecutiveUprightCount++;
        if (consecutiveUprightCount >= 2) { // 2 consecutive upright checks after 15s latch (fast clear even with HTTP loops)
          crashDetected = false;
          consecutiveUprightCount = 0;
          consecutiveTiltCrashCount = 0;
          stopSiren();
          Serial.println("[INFO] ✓ Vehicle restored upright — Crash cleared & Siren silenced");
          sendLiveToFirebase();
        }
      } else {
        consecutiveUprightCount = 0;
      }
    }
  }

  // -- Vibration sensor / anti-theft state management -------------------------
  if (!engineRunning) {
    // Step 1: Automatically enable system every time engine stops
    if (!antiTheftEnabled) {
      antiTheftEnabled = true;
      engineOffTime = millis();
      consecutiveVibrations = 0;
      Serial.println("\r\n[ANTI-THEFT] Engine stopped -- activating vibration sensor in 10s (grace period)...");
      Serial.printf("[ANTI-THEFT] Baseline: GPIO%d = %s\r\n",
                    vibrationSensorPin, digitalRead(vibrationSensorPin) ? "HIGH" : "LOW");
    }

    // Step 2: Arm vibration sensor after 10s grace period
    if (!antiTheftArmed && (millis() - engineOffTime >= ARM_DELAY)) {
      antiTheftArmed = true;
      theftDetectionCount = 0;
      theftAlertSent = false;
      consecutiveVibrations = 0;
      noInterrupts();
      isrPulseCount = 0;
      interrupts();
      vibrationWindowStart = millis();
      Serial.println("\r\n[ANTI-THEFT] 🛡️ ARMED! Vibration sensor activated (movement triggers buzzer + GSM SMS)...");
      Serial.printf("[ANTI-THEFT] GPIO %d baseline at arm: %s | Filter: %d pulses within %lums\r\n",
                    vibrationSensorPin, digitalRead(vibrationSensorPin) ? "HIGH" : "LOW",
                    THEFT_DETECTION_REQUIRED, VIBRATION_WINDOW_MS);
      playConfirmBeep();
    }

  } else {
    // Engine running or at start -- disarm anti-theft (vibration sensor inactive during ride)
    if (antiTheftArmed || antiTheftEnabled) {
      Serial.println("[ANTI-THEFT] 🔓 Disarmed -- engine running / at start (vibration sensor inactive)");
      antiTheftArmed = false;
      antiTheftEnabled = false;
      theftDetectionCount = 0;
      theftAlertSent = false;
      consecutiveVibrations = 0;
      stopSiren();
    }
  }

  // ✅ REAL-TIME MPU6050 SERIAL TELEMETRY (Every 1 second)
  static unsigned long lastMPULogTime = 0;
  if (millis() - lastMPULogTime >= 1000) {
    if (MPU6050_ENABLED) {
      Serial.printf("[MPU6050] Lean: %.1f° (Roll: %.1f°, Pitch: %.1f°) | Accel: %.2fg | Engine: %s | State: %s\r\n",
                    currentLeanAngle, currentRoll, currentPitch, currentTotalAccel / 9.80665,
                    engineRunning ? "RUNNING" : "STOPPED",
                    crashDetected ? "CRASH ALERT" : "NORMAL");
    }
    lastMPULogTime = millis();
  }

  // ✅ NEW: Helmet connection monitoring
  if (millis() - lastHelmetCheck > HELMET_CHECK_INTERVAL) {
    checkHelmetConnection();
    lastHelmetCheck = millis();
  }
  
  // ✅ ENHANCED: Auto-shutdown logic is now handled in checkComprehensiveSecurity()
  // This ensures consistent 5-second timeout enforcement

  // Alcohol monitoring — 500ms poll matches helmet write rate
  if (millis() - lastAlcoholCheck > ALCOHOL_CHECK_INTERVAL) {
    checkAlcoholStatus();
    lastAlcoholCheck = millis();
  }

  // ── GSM background retry — non-blocking state machine ────────────────────
  tickGSMInit();

  // ── Alcohol safety enforcement — runs every loop ─────────────────────────
  if (alcoholDetected && engineRunning) {
    Serial.println("[ALCOHOL] DANGER — cutting ignition!");
    triggerAlcoholShutdown();
  }

  // Automatic engine control (auto-mode only)
  if (autoEngineControl) {
    if (!alcoholDetected && engineStartRequested && !engineRunning) {
      Serial.println("\r\n✅ AUTO-START: Alcohol cleared!");
      startEngine();
    }
  }

  // ✅ REAL-TIME: Fast sensor monitoring every 500ms
  if (millis() - lastSensorPrint > SENSOR_PRINT_INTERVAL) {
    int vibReading = digitalRead(vibrationSensorPin);
    const char* antiTheftStatus = antiTheftArmed ? (sirenActive ? "🚨 ALARM" : ((millis() - lastSirenStopTime < SIREN_SETTLE_MS) ? "⏳ SETTLING" : "🛡️ ARMED")) : (engineRunning ? "🔓 RIDING" : "⏳ ARMING");
    Serial.printf("[SENSORS] Accel: %.2fg | Lean: %.1f° | Speed: %.1f kph | VibPin(GPIO%d): %s | AntiTheft: %s %s\r\n", 
                  currentTotalAccel / 9.80665f, currentLeanAngle, currentSpeed,
                  vibrationSensorPin, vibReading ? "HIGH" : "LOW",
                  antiTheftStatus,
                  MPU6050_ENABLED ? "" : "(MPU6050 BYPASSED)");
    lastSensorPrint = millis();
  }

  // ✅ QUICK STATUS: System status every 1 second
  if (millis() - lastQuickStatus > QUICK_STATUS_INTERVAL) {
    Serial.printf("[STATUS] Engine:%s | Relay:%s | Helmet:%s | Alcohol:%s | Security:%s\r\n",
                  engineRunning ? "RUN" : "STOP",
                  (digitalRead(relayPin) == RELAY_ENGINE_ON) ? "ON" : "OFF",
                  helmetConnected ? "CONN" : "DISC",
                  alcoholDetected ? "DANGER" : "SAFE",
                  systemInSecureMode ? "SECURE" : "NORMAL");
    lastQuickStatus = millis();
  }

  // ✅ REAL-TIME: Firebase updates every 250ms for faster dashboard response
  if (millis() - lastRealtimeUpdate > REALTIME_INTERVAL) {
    sendLiveToFirebase();
    lastRealtimeUpdate = millis();
  }

  // ✅ FIX: Remove delay for faster crash detection
  // MPU6050 reads continuously without delay
  
  // ✅ STARTER SAFETY: Check starter timeout
  checkStarterTimeout();

  
  yield();  // Allow WiFi/system tasks to run
}

static uint64_t lastSyncedEpoch = 0;
static unsigned long lastSyncedMillis = 0;

uint64_t getEpochTimestamp() {
  time_t now;
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 20)) {
    time(&now);
    lastSyncedEpoch = ((uint64_t)now) * 1000ULL;
    lastSyncedMillis = millis();
    return lastSyncedEpoch + (millis() % 1000);
  }
  if (lastSyncedEpoch > 0) {
    return lastSyncedEpoch + (millis() - lastSyncedMillis);
  }
  // Fallback monotonic epoch when hotspot NTP hasn't synced yet so every heartbeat PUT has a unique advancing timestamp!
  return 1746057600000ULL + (uint64_t)millis();
}

bool sendMotorcycleHeartbeat(bool isActive) {
  if (WiFi.status() != WL_CONNECTED) return false;

  uint64_t timestamp = getEpochTimestamp();

  StaticJsonDocument<192> doc;
  doc["status"] = isActive ? "On" : "Off";
  doc["lastHeartbeat"] = timestamp;
  doc["timestamp"] = timestamp;
  doc["uptime"] = millis();
  doc["engineRunning"] = engineRunning;

  String payload;
  serializeJson(doc, payload);

  HTTPClient http;
  http.setTimeout(1500);  // Explicit 1.5s timeout — must complete before next heartbeat
  String url = firebaseHost + "/helmet_public/" + userUID + "/devices/motorcycle.json?auth=" + firebaseAuth;
  http.begin(url);
  http.addHeader("Content-Type", "application/json");

  int code = http.PUT(payload);
  http.end();

  if (code == HTTP_CODE_OK) {
    // ✅ Update lastWiFiConnected here so security checks don't false-trigger
    lastWiFiConnected = millis();
    lastFirebaseSuccess = millis();
    Serial.printf("[HEARTBEAT] ✓ Sent\r\n");
    return true;
  } else {
    Serial.printf("[HEARTBEAT] ✗ Failed: HTTP %d\r\n", code);
    return false;
  }
}

// ✅ NOTE: Vibration detection is now done DIRECTLY in loop() for instant response
// This function is kept for reference but not used anymore
void handleAntiTheftWithVibrationSensor_OLD() {
  // ✅ ULTRA-SENSITIVE VIBRATION DETECTION:
  // - Detects ANY state change (LOW→HIGH or HIGH→LOW)
  // - 50ms debounce = catches even slightest movements
  // - Triggers IMMEDIATELY on any vibration (no confirmation needed)
  // - Fast buzzer response (8 quick beeps)
  // - Sensor behavior: Normal=LOW, Vibration=HIGH (active high sensor)
  
  if (!antiTheftEnabled) {
    antiTheftEnabled = true;
    engineOffTime = millis();
    consecutiveVibrations = 0;
    Serial.println("\r\n[ANTI-THEFT] 🛡️ System enabled - arming in 10 seconds...");
    return;
  }

  if (!antiTheftArmed && (millis() - engineOffTime >= ARM_DELAY)) {
    antiTheftArmed = true;
    theftDetectionCount = 0;
    theftAlertSent = false;
    consecutiveVibrations = 0;
    Serial.println("\r\n[ANTI-THEFT] 🛡️ ARMED! Ultra-sensitive vibration detection active...");
    Serial.printf("[ANTI-THEFT] 📍 Monitoring GPIO %d (any movement triggers alarm)\r\n", vibrationSensorPin);
    
    // Confirmation chirp � arming confirmed
      playConfirmBeep();
  }

  if (antiTheftArmed) {
    int vibrationDetected = digitalRead(vibrationSensorPin);
    unsigned long currentTime = millis();
    
    // Track state changes
    static int lastVibrationState = LOW;  // Start with LOW (normal state for active-high sensor)
    
    // ✅ ULTRA-SENSITIVE: Detect ANY state change (LOW→HIGH or HIGH→LOW)
    // This catches even the slightest movement that causes brief pin changes
    bool stateChanged = (vibrationDetected != lastVibrationState);
    
    if (stateChanged) {
      unsigned long timeSinceLastVibration = currentTime - lastVibrationTime;
      
      // ✅ ULTRA-FAST DEBOUNCE: Only 50ms (catches slightest movement)
      if (timeSinceLastVibration >= VIBRATION_DEBOUNCE) {
        consecutiveVibrations++;
        lastVibrationTime = currentTime;
        
        Serial.printf("\r\n🚨🚨 [ANTI-THEFT] VIBRATION DETECTED #%d! 🚨🚨\r\n", consecutiveVibrations);
        Serial.printf("[ANTI-THEFT] 📍 GPIO %d: %s → %s (movement detected)!\r\n", 
                      vibrationSensorPin,
                      lastVibrationState ? "HIGH" : "LOW",
                      vibrationDetected ? "HIGH" : "LOW");

        // Siren alert — non-blocking
          startSiren();

        // ✅ SMS alert with cooldown (prevent spam)
        unsigned long timeSinceLastAlert = currentTime - lastTheftAlert;
        
        if (timeSinceLastAlert >= THEFT_ALERT_COOLDOWN) {
          Serial.println("[ANTI-THEFT] 📱 Sending SMS + Firebase alert...");
          triggerTheftAlert();
          lastTheftAlert = currentTime;
          theftAlertSent = true;
        } else {
          Serial.printf("[ANTI-THEFT] ⏳ SMS cooldown active (%lu seconds remaining)\r\n", 
                        (THEFT_ALERT_COOLDOWN - timeSinceLastAlert) / 1000);
        }
      } else {
        // Movement detected but still in debounce period
        Serial.printf("[VIBRATION] 🔍 Movement detected but debouncing (%lu ms remaining)\r\n", 
                      VIBRATION_DEBOUNCE - timeSinceLastVibration);
      }
    }
    
    // ✅ CONTINUOUS MONITORING: Show sensor reading every 5 seconds for debugging
    static unsigned long lastDebugPrint = 0;
    if (millis() - lastDebugPrint > 5000) {
      Serial.printf("[VIBRATION] Status: %s | Armed: YES | Detections: %d | Sensitivity: ULTRA-HIGH\r\n", 
                    vibrationDetected ? "HIGH" : "LOW",
                    consecutiveVibrations);
      lastDebugPrint = millis();
    }
    
    // ✅ UPDATE STATE: Track for next iteration
    lastVibrationState = vibrationDetected;
    
    // ✅ RESET COUNTER: After 30 seconds of no activity
    if (consecutiveVibrations > 0 && (currentTime - lastVibrationTime) > 30000) {
      consecutiveVibrations = 0;
      Serial.println("[ANTI-THEFT] ✓ Counter reset (30s inactivity)");
    }
  }
}

void triggerTheftAlert() {
  Serial.println("\r\n🚨🚨🚨 THEFT ALERT! 🚨🚨🚨");

  // Buzzer is already running via the non-blocking state machine in loop().
  // No blocking delay() here — just do the Firebase + SMS work.

  String location = "Location unavailable";
  if (gps.location.isValid()) {
    location = "https://maps.google.com/?q=" + String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
  } else if (lastValidLat != 0.0 && lastValidLng != 0.0) {
    location = "https://maps.google.com/?q=" + String(lastValidLat, 6) + "," + String(lastValidLng, 6) + " (Last Known)";
  }

  String message = "VIGILERT THEFT ALERT!\nUnauthorized movement detected!\nLoc: " + location;

  Serial.println("[ANTI-THEFT] 📱 Sending SMS to emergency contacts...");
  sendSMSToAllContacts(message, "theft");

  logTheftToFirebase(location);
}

// ── GSM non-blocking state machine ────────────────────────────────────────
// Replaces the blocking initializeGSM() with a state machine that advances
// one step per loop iteration. No delay() — uses millis() for all timing.

// Call this every loop — advances the state machine one step at a time
void tickGSMInit() {
  if (gsmReady) return;  // Already initialized

  unsigned long now = millis();

  switch (gsmInitState) {
    case GSM_IDLE:
      if (now < gsmStateTimer) break; // Respect 30s retry cooldown
      Serial.println("[GSM] Starting non-blocking init...");
      while (gsmSerial.available()) gsmSerial.read();  // flush
      gsmAttempt   = 0;
      gsmStateTimer = now;
      gsmInitState  = GSM_FLUSH;
      break;

    case GSM_FLUSH:
      // Wait 500ms for module to settle, then start AT attempts
      if (now - gsmStateTimer >= 500) {
        gsmInitState = GSM_AT_SEND;
      }
      break;

    case GSM_AT_SEND:
      if (gsmAttempt == 7) {
        // Auto-try swapped RX/TX pins (RX=5, TX=4) in case TX/RX wires are reversed
        Serial.println("[GSM] Trying swapped pins RX:5, TX:4...");
        gsmSerial.end();
        gsmSerial.begin(9600, SERIAL_8N1, GSM_TX, GSM_RX);
      } else if (gsmAttempt == 14) {
        // Restore default RX:4, TX:5
        gsmSerial.end();
        gsmSerial.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);
      }
      if (gsmAttempt >= 15) {
        // Exhausted attempts — wait 30s then retry from scratch
        Serial.println("[GSM] No response after 15 attempts — will retry in 30s");
        gsmInitState  = GSM_IDLE;
        gsmStateTimer = now + 30000;
        break;
      }
      gsmSerial.println("AT");
      gsmAttempt++;
      gsmStateTimer = now;
      gsmInitState  = GSM_AT_WAIT;
      break;

    case GSM_AT_WAIT:
      // Read response for up to 800ms
      {
        String resp = "";
        while (gsmSerial.available()) resp += (char)gsmSerial.read();
        if (resp.indexOf("OK") != -1) {
          Serial.printf("[GSM] OK on attempt %d\r\n", gsmAttempt);
          gsmInitState  = GSM_SETUP_ECHO;
          gsmStateTimer = now;
        } else if (now - gsmStateTimer >= 800) {
          // No response yet — try again
          gsmInitState = GSM_AT_SEND;
        }
      }
      break;

    case GSM_SETUP_ECHO:
      if (now - gsmStateTimer >= 200) {
        gsmSerial.println("ATE0");   // echo off
        gsmSerial.println("AT+CMGF=1");  // SMS text mode
        gsmStateTimer = now;
        gsmInitState  = GSM_SETUP_CMGF;
      }
      break;

    case GSM_SETUP_CMGF:
      if (now - gsmStateTimer >= 500) {
        while (gsmSerial.available()) gsmSerial.read();  // flush responses
        gsmReady     = true;
        gsmInitState = GSM_DONE;
        Serial.println("[GSM] Ready!");
      }
      break;

    case GSM_DONE:
      break;  // Nothing to do
  }
}

// Legacy blocking init — kept for startup only (called once in setup)
// Uses the non-blocking machine but blocks until done or timeout
void initializeGSM() {
  Serial.println("[GSM] Initializing...");
  gsmInitState  = GSM_IDLE;
  gsmStateTimer = 0;
  gsmReady      = false;
  unsigned long deadline = millis() + 8000;  // 8s max at startup
  while (!gsmReady && millis() < deadline) {
    while (gpsSerial.available()) gps.encode(gpsSerial.read()); // Keep draining GPS!
    tickGSMInit();
    delay(10);
  }
  if (!gsmReady) {
    Serial.println("[GSM] Not ready at startup — will retry in background");
  }
}

// ─────────────────────────────────────────────────────────────────────────────
// GSM AT Helpers: Flush buffer, wait for expected token, normalize phone & ASCII
// ─────────────────────────────────────────────────────────────────────────────
String sendATCommand(const String &cmd, const char* expected, unsigned long timeoutMs) {
  // Flush any leftover bytes from previous commands so stale "OK" never causes false positives!
  while (gsmSerial.available()) gsmSerial.read();

  if (cmd.length() > 0) {
    gsmSerial.print(cmd);
    gsmSerial.print("\r\n");
  }

  String resp = "";
  unsigned long start = millis();
  while (millis() - start < timeoutMs) {
    while (gsmSerial.available()) {
      char c = (char)gsmSerial.read();
      resp += c;
    }
    if (expected != nullptr && strlen(expected) > 0 && resp.indexOf(expected) != -1) {
      break;
    }
    if (resp.indexOf("ERROR") != -1) {
      break;
    }
    delay(10);
  }
  return resp;
}

String normalizePhoneNumber(String phone) {
  String clean = "";
  for (unsigned int i = 0; i < phone.length(); i++) {
    char c = phone.charAt(i);
    if ((c >= '0' && c <= '9') || (c == '+' && clean.length() == 0)) {
      clean += c;
    }
  }
  // Convert Philippine local format 09XXXXXXXXX -> +639XXXXXXXXX for full carrier compatibility
  if (clean.length() == 11 && clean.startsWith("09")) {
    clean = "+63" + clean.substring(1);
  } else if (clean.length() == 12 && clean.startsWith("639")) {
    clean = "+" + clean;
  }
  return clean;
}

String sanitizeSmsAscii(const String &msg) {
  // Strip UTF-8 emojis / non-ASCII bytes that break SIM800L GSM-7 text mode,
  // and keep within 158 chars for single-segment SMS reliability.
  String out = "";
  for (unsigned int i = 0; i < msg.length(); i++) {
    unsigned char c = (unsigned char)msg.charAt(i);
    if (c == '\n' || (c >= 32 && c <= 126)) {
      out += (char)c;
    }
  }
  out.trim();
  if (out.length() > 158) {
    out = out.substring(0, 158);
  }
  return out;
}

void printGSMStatus() {
  Serial.println("[GSM] ── Diagnostics ──");
  String atResp = sendATCommand("AT", "OK", 1000);
  atResp.trim();
  Serial.println("[GSM] AT: " + (atResp.length() ? atResp : "NO RESPONSE"));

  String pinResp = sendATCommand("AT+CPIN?", "OK", 1500);
  pinResp.replace("\r", " "); pinResp.replace("\n", " "); pinResp.trim();
  Serial.println("[GSM] SIM (CPIN): " + pinResp);

  String csqResp = sendATCommand("AT+CSQ", "OK", 1500);
  csqResp.replace("\r", " "); csqResp.replace("\n", " "); csqResp.trim();
  Serial.println("[GSM] Signal (CSQ): " + csqResp);

  String cregResp = sendATCommand("AT+CREG?", "OK", 1500);
  cregResp.replace("\r", " "); cregResp.replace("\n", " "); cregResp.trim();
  Serial.println("[GSM] Network (CREG): " + cregResp);

  String copsResp = sendATCommand("AT+COPS?", "OK", 1500);
  copsResp.replace("\r", " "); copsResp.replace("\n", " "); copsResp.trim();
  Serial.println("[GSM] Carrier (COPS): " + copsResp);
}

// ─────────────────────────────────────────────────────────────────────────────
// SMS: Send to a single number (verified '>' prompt + genuine '+CMGS:' reply)
// ─────────────────────────────────────────────────────────────────────────────
bool sendSMS(String phoneNumber, String message) {
  if (!gsmReady) {
    Serial.println("[GSM] ❌ Not ready");
    return false;
  }

  String targetPhone = normalizePhoneNumber(phoneNumber);
  String cleanMsg    = sanitizeSmsAscii(message);

  // 1. Check SIM & cellular network registration before attempting SMS
  String csq  = sendATCommand("AT+CSQ", "OK", 1000);
  String creg = sendATCommand("AT+CREG?", "OK", 1000);
  csq.replace("\r", " "); csq.replace("\n", " "); csq.trim();
  creg.replace("\r", " "); creg.replace("\n", " "); creg.trim();
  Serial.printf("[GSM] Pre-send check | %s | %s\r\n", csq.c_str(), creg.c_str());

  if (creg.indexOf(",1") == -1 && creg.indexOf(",5") == -1) {
    // Try forcing automatic carrier selection once before giving up
    sendATCommand("AT+COPS=0", "OK", 2500);
    delay(1500);
    creg = sendATCommand("AT+CREG?", "OK", 1000);
    creg.replace("\r", " "); creg.replace("\n", " "); creg.trim();
    if (creg.indexOf(",1") == -1 && creg.indexOf(",5") == -1) {
      if (creg.indexOf(",3") != -1) {
        Serial.println("[GSM] ❌ Carrier DENIED SIM registration (+CREG: 0,3)!");
        Serial.println("[GSM]    Cause: SIM card inside GSM module is either unregistered (SIM Reg Act), expired/deactivated, or 4G-only (e.g. DITO) on a 2G SIM800L.");
        Serial.println("[GSM]    Fix: Insert an active, registered Globe/TM (2G-compatible) SIM with SMS load.");
      } else if (creg.indexOf(",2") != -1) {
        Serial.println("[GSM] ❌ SIM is still searching for 2G signal (+CREG: 0,2) — check GSM antenna or move near window.");
      } else {
        Serial.println("[GSM] ❌ SIM is NOT registered on cellular network (" + creg + ") — check SIM seating, antenna, and 4V/2A power.");
      }
      return false;
    }
  }

  // 2. Enable verbose SMS errors, GSM-7 charset, and SMS Text Mode (and consume each OK cleanly!)
  sendATCommand("AT+CMEE=2", "OK", 1000);
  sendATCommand("AT+CSCS=\"GSM\"", "OK", 1000);
  String cmgfResp = sendATCommand("AT+CMGF=1", "OK", 1500);
  if (cmgfResp.indexOf("OK") == -1) {
    Serial.println("[GSM] ❌ Failed to set SMS text mode (AT+CMGF=1): " + cmgfResp);
    return false;
  }

  Serial.printf("[GSM] 📱 Sending SMS (%d chars) to: %s\r\n", cleanMsg.length(), targetPhone.c_str());

  // 3. Send AT+CMGS and WAIT for the '>' prompt (up to 4 seconds)
  String promptResp = sendATCommand("AT+CMGS=\"" + targetPhone + "\"", ">", 4000);
  if (promptResp.indexOf(">") == -1) {
    // Cancel any partial SMS state with ESC (27)
    gsmSerial.write(27);
    delay(100);
    promptResp.replace("\r", " "); promptResp.replace("\n", " "); promptResp.trim();
    Serial.println("[GSM] ❌ Modem did not return '>' prompt: " + promptResp);
    return false;
  }

  // 4. Send pure GSM-7 ASCII message body + Ctrl+Z (0x1A)
  while (gsmSerial.available()) gsmSerial.read();
  gsmSerial.print(cleanMsg);
  delay(100);
  gsmSerial.write(26);  // Ctrl+Z to transmit

  // 5. Wait up to 12 seconds STRICTLY for '+CMGS:' (real carrier SMSC acceptance!)
  String sendResp = "";
  unsigned long sendStart = millis();
  bool gotCmgs = false;
  bool gotError = false;

  while (millis() - sendStart < 12000) {
    while (gsmSerial.available()) {
      sendResp += (char)gsmSerial.read();
    }
    if (sendResp.indexOf("+CMGS:") != -1 && sendResp.indexOf("OK") != -1) {
      gotCmgs = true;
      break;
    }
    if (sendResp.indexOf("ERROR") != -1) {
      gotError = true;
      break;
    }
    delay(30);
  }

  String logResp = sendResp;
  logResp.replace("\r", " ");
  logResp.replace("\n", " ");
  logResp.trim();

  if (gotCmgs) {
    Serial.println("[GSM] ✅ Carrier accepted SMS! Modem reply: " + logResp);
    return true;
  }

  if (gotError) {
    Serial.println("[GSM] ❌ Modem rejected SMS: " + logResp);
    Serial.println("[GSM]    (Check SIM load/balance, SMSC number, and 2A power stability during TX)");
  } else {
    Serial.println("[GSM] ❌ SMS send timed out (12s). Modem reply: " + (logResp.length() ? logResp : "EMPTY"));
    Serial.println("[GSM]    (SIM800L may have browned out during 2A GSM transmit burst — use dedicated 4V/2A power or 1000uF cap)");
  }
  return false;
}

// ─────────────────────────────────────────────────────────────────────────────
// SMS: Fetch emergency contacts from Firebase and send SMS to all of them
// Firebase path: /users/{userUID}/emergencyContacts
// Each contact has: name, phone, relationship
// alertType: "crash" | "theft" | "alcohol"
// ─────────────────────────────────────────────────────────────────────────────
void sendSMSToAllContacts(String message, String alertType) {
  if (!gsmReady) {
    Serial.println("[SMS] ❌ GSM not ready — cannot send alerts");
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[SMS] ❌ No WiFi — cannot fetch contacts");
    return;
  }

  Serial.println("[SMS] 📡 Fetching emergency contacts from Firebase...");

  HTTPClient http;
  http.setTimeout(5000);
  String contactsUrl = firebaseHost + "/users/" + userUID + "/emergencyContacts.json?auth=" + firebaseAuth;
  http.begin(contactsUrl);

  int httpCode = http.GET();
  String response = "";
  if (httpCode == HTTP_CODE_OK) {
    response = http.getString();
  }
  http.end();

  // If /users returned null or empty, also check /helmet_public/
  if (response == "null" || response.length() <= 2) {
    HTTPClient http2;
    http2.setTimeout(5000);
    String pubUrl = firebaseHost + "/helmet_public/" + userUID + "/emergencyContacts.json?auth=" + firebaseAuth;
    http2.begin(pubUrl);
    int pubCode = http2.GET();
    if (pubCode == HTTP_CODE_OK) {
      response = http2.getString();
    }
    http2.end();
  }

  if (response == "null" || response.length() <= 2) {
    Serial.println("[SMS] ⚠️ No emergency contacts found in Firebase");
    return;
  }

  Serial.println("[SMS] ✅ Contacts received — parsing...");

  // Manual JSON parsing — scan for every "phone" field in the response
  // Firebase returns: {"key1":{"name":"...","phone":"...","relationship":"..."},...}
  int validContactsFound = 0;
  int sentCount = 0;
  int pos = 0;

  while (true) {
    // Find next "phone" key
    int phoneIdx = response.indexOf("\"phone\":", pos);
    if (phoneIdx == -1) break;

    // Extract phone value (the string after "phone":)
    int valueStart = response.indexOf("\"", phoneIdx + 8) + 1;
    int valueEnd   = response.indexOf("\"", valueStart);
    if (valueStart <= 0 || valueEnd <= valueStart) {
      pos = phoneIdx + 8;
      continue;
    }

    String phone = response.substring(valueStart, valueEnd);
    phone.trim();

    // Extract name for logging (best-effort, look backwards from phone field)
    String contactName = "Contact";
    int nameIdx = response.lastIndexOf("\"name\":", phoneIdx);
    if (nameIdx != -1 && nameIdx > pos) {
      int nStart = response.indexOf("\"", nameIdx + 7) + 1;
      int nEnd   = response.indexOf("\"", nStart);
      if (nStart > 0 && nEnd > nStart) {
        contactName = response.substring(nStart, nEnd);
      }
    }

    if (phone.length() >= 10) {
      validContactsFound++;
      Serial.printf("[SMS] 📱 Sending %s alert to %s (%s)...\r\n",
                    alertType.c_str(), contactName.c_str(), phone.c_str());
      bool sent = sendSMS(phone, message);
      if (sent) {
        Serial.printf("[SMS] ✅ Sent to %s\r\n", contactName.c_str());
        sentCount++;
      } else {
        Serial.printf("[SMS] ❌ Failed to send to %s\r\n", contactName.c_str());
      }
      delay(500);  // Brief pause between SMS sends
    }

    pos = valueEnd + 1;
  }

  if (validContactsFound == 0) {
    Serial.println("[SMS] ⚠️ No valid phone numbers found in contacts");
  } else if (sentCount == 0) {
    Serial.printf("[SMS] ❌ Found %d valid contact(s), but 0 SMS sent (check [GSM] error above)\r\n", validContactsFound);
  } else {
    Serial.printf("[SMS] ✅ Alert sent to %d/%d contact(s)\r\n", sentCount, validContactsFound);
  }
}

void logTheftToFirebase(String location) {
  if (WiFi.status() != WL_CONNECTED) return;

  uint64_t timestamp = getEpochTimestamp();

  StaticJsonDocument<256> doc;
  doc["timestamp"] = timestamp;
  doc["type"] = "theft_attempt";
  doc["location"] = location;
  doc["vibrationDetected"] = true;
  doc["armed"] = antiTheftArmed;
  doc["alertTime"] = timestamp;

  String payload;
  serializeJson(doc, payload);

  // Write to /theft_alerts
  HTTPClient http;
  String theftPath = "/helmet_public/" + userUID + "/theft_alerts.json?auth=" + firebaseAuth;
  http.begin(firebaseHost + theftPath);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(payload);
  if (code == HTTP_CODE_OK) {
    Serial.println("[FIREBASE] ✓ Theft alert logged to /theft_alerts");
  } else {
    Serial.printf("[FIREBASE] ✗ Theft alert failed: %d\r\n", code);
  }
  http.end();

  // ✅ Also write to /alerts so BOTH dashboards show the alert card immediately
  StaticJsonDocument<256> alertDoc;
  alertDoc["timestamp"] = timestamp;
  alertDoc["type"] = "theft";
  alertDoc["message"] = "🚨 Anti-Theft Alert!";
  alertDoc["details"] = "Unauthorized movement detected. Location: " + location;
  alertDoc["severity"] = "high";

  String alertPayload;
  serializeJson(alertDoc, alertPayload);

  HTTPClient http2;
  String alertsPath = "/helmet_public/" + userUID + "/alerts.json?auth=" + firebaseAuth;
  http2.begin(firebaseHost + alertsPath);
  http2.addHeader("Content-Type", "application/json");
  int alertCode = http2.POST(alertPayload);
  if (alertCode == HTTP_CODE_OK) {
    Serial.println("[FIREBASE] ✓ Theft alert written to /alerts");
  } else {
    Serial.printf("[FIREBASE] ✗ Theft /alerts write failed: %d\r\n", alertCode);
  }
  http2.end();
}

// ── MPU6050 I2C Register Health Check, Auto-Recovery & Baseline Calibration ──
static uint8_t readMpuReg(uint8_t reg, bool &ok) {
  Wire.beginTransmission(mpuI2cAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    ok = false;
    return 0;
  }
  if (Wire.requestFrom((int)mpuI2cAddr, 1) != 1) {
    ok = false;
    return 0;
  }
  ok = true;
  return Wire.read();
}

bool checkMPU6050Health() {
  bool ok1 = false, ok2 = false;
  uint8_t pwrMgmt1    = readMpuReg(0x6B, ok1); // PWR_MGMT_1: bit 6 (0x40) = SLEEP
  uint8_t accelConfig = readMpuReg(0x1C, ok2); // ACCEL_CONFIG: bits 4:3 = 0x18 for ±16g
  if (!ok1 || !ok2) return false;
  if (pwrMgmt1 & 0x40) return false;           // Chip reset into SLEEP mode after brownout
  if ((accelConfig & 0x18) != 0x18) return false; // Range reset from ±16g to ±2g (causes 8x false accel!)
  return true;
}

bool recoverMPU6050() {
  Serial.println("[MPU6050] 🔄 I2C/Register fault detected — re-initializing MPU6050...");
  Wire.end();
  delay(15);
  Wire.begin(21, 22);
  Wire.setClock(100000);
  Wire.setTimeOut(50);
  delay(20);
  if (mpu.begin(mpuI2cAddr)) {
    mpu.setAccelerometerRange(MPU6050_RANGE_16_G);
    mpu.setGyroRange(MPU6050_RANGE_2000_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.println("[MPU6050] ✅ Recovered successfully (±16g active)");
    return true;
  }
  Serial.println("[MPU6050] ❌ Recovery attempt failed — will retry");
  return false;
}

void calibrateMPU6050Baseline() {
  Serial.println("[MPU6050] 🧭 Calibrating resting baseline orientation (keep module still)...");
  float sumAx = 0.0f, sumAy = 0.0f, sumAz = 0.0f;
  int validCount = 0;

  for (int i = 0; i < 30; i++) {
    sensors_event_t a, g, t;
    if (mpu.getEvent(&a, &g, &t)) {
      float mag = sqrt(a.acceleration.x * a.acceleration.x +
                       a.acceleration.y * a.acceleration.y +
                       a.acceleration.z * a.acceleration.z);
      if (!isnan(mag) && mag >= 6.0f && mag <= 14.0f) {
        sumAx += a.acceleration.x;
        sumAy += a.acceleration.y;
        sumAz += a.acceleration.z;
        validCount++;
      }
    }
    delay(10);
  }

  if (validCount >= 10) {
    float avgAx = sumAx / validCount;
    float avgAy = sumAy / validCount;
    float avgAz = sumAz / validCount;
    float mag = sqrt(avgAx * avgAx + avgAy * avgAy + avgAz * avgAz);
    if (mag >= 6.0f) {
      mpuBaseGravity = mag;
      mpuBaseUx = avgAx / mag;
      mpuBaseUy = avgAy / mag;
      mpuBaseUz = avgAz / mag;
      mpuBaseRoll  = atan2(avgAy, avgAz) * 180.0f / PI;
      mpuBasePitch = atan2(-avgAx, sqrt(avgAy * avgAy + avgAz * avgAz)) * 180.0f / PI;
      mpuCalibrated = true;
      currentTotalAccel = 9.80665f;
      currentRoll = 0.0f;
      currentPitch = 0.0f;
      currentLeanAngle = 0.0f;
      Serial.printf("[MPU6050] ✅ Baseline calibrated (%d samples) | Gravity: %.2f m/s² | Zeroed to 0.0°\r\n",
                    validCount, mpuBaseGravity);
      return;
    }
  }
  Serial.println("[MPU6050] ⚠️ Calibration skipped (unstable reads) — using default upright axis");
}

void triggerCrashShutdown(float impact, float roll) {
  Serial.println("\r\n⚠️⚠️⚠️ CRASH DETECTED! ⚠️⚠️⚠️");
  Serial.printf("Impact: %.2f g | Lean/Roll: %.1f°\r\n", impact, roll);
  
  // Cut ignition immediately
  digitalWrite(relayPin, RELAY_ENGINE_OFF);
  engineRunning = false;
  crashDetected = true;
  lastCrashTime = millis();
  
  Serial.printf("🚨 Relay GPIO %d = %d (OFF - Ignition Cut)\r\n", relayPin, digitalRead(relayPin));
  
  sendLiveToFirebase(); // 1. Update /live FIRST so dashboard Vehicle Status card turns RED in <100ms!
  sendCrashToFirebase(impact, roll); // 2. Log detailed crash record to /crashes and /alerts
  
  // ✅ SMS alert to all emergency contacts
  String location = "Location unavailable";
  if (gps.location.isValid()) {
    location = "https://maps.google.com/?q=" + String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
  }
  String crashMsg = "VIGILERT CRASH ALERT!\n"
                    "Impact: " + String(impact, 1) + "g | Lean: " + String(abs(roll), 1) + " deg\n"
                    "Engine shut off.\n"
                    "Loc: " + location;
  Serial.println("[CRASH] 📱 Sending SMS to emergency contacts...");
  sendSMSToAllContacts(crashMsg, "crash");

  // Start siren — non-blocking, continues while loop runs
  startSiren();
}

void startEngine() {
  Serial.println("\r\n[ENGINE] startEngine() called");
  
  // ✅ ENHANCED: Comprehensive security checks before engine start
  unsigned long currentTime = millis();
  unsigned long timeSinceWiFi = currentTime - lastWiFiConnected;
  unsigned long timeSinceHelmet = currentTime - lastHelmetUpdateTime;
  
  bool wifiOK   = (lastWiFiConnected > 0) && (timeSinceWiFi <= WIFI_TIMEOUT);
  // Use helmetConnected boolean directly — it's kept current by checkHelmetConnection()
  // Don't use timeSinceHelmet here: the check runs every 2s so the timestamp
  // can be up to 2s stale even when the helmet is live.
  bool helmetOK = helmetConnected;
  bool alcoholOK = !alcoholDetected;
  // Auto-clear crash alert if vehicle is currently sitting upright
  if (crashDetected && currentLeanAngle < 30.0 && currentTotalAccel < 15.0) {
    crashDetected = false;
    Serial.println("[ENGINE] ✓ Vehicle is currently upright -- auto-cleared previous crash alert!");
    sendLiveToFirebase();
  }

  bool crashOK   = !crashDetected;
  
  Serial.printf("[ENGINE] WiFi: %s (%lu ms ago)\r\n", wifiOK ? "OK ✅" : "TIMEOUT ❌", timeSinceWiFi);
  Serial.printf("[ENGINE] Helmet: %s (%lu ms ago)\r\n", helmetOK ? "OK ✅" : "TIMEOUT ❌", timeSinceHelmet);
  Serial.printf("[ENGINE] Alcohol: %s\r\n", alcoholOK ? "SAFE ✅" : "DETECTED ❌");
  Serial.printf("[ENGINE] Crash: %s\r\n", crashOK ? "NONE ✅" : "DETECTED ❌");
  Serial.printf("[ENGINE] Current state: %s\r\n", engineRunning ? "RUNNING" : "STOPPED");
  
  // ✅ 1. WiFi Security Check
  if (!wifiOK) {
    Serial.println("\r\n❌ ENGINE START BLOCKED - WiFi TIMEOUT!");
    Serial.printf("💡 WiFi disconnected for %lu ms (>%lu ms limit)\r\n", timeSinceWiFi, WIFI_TIMEOUT);
    digitalWrite(relayPin, RELAY_ENGINE_OFF);
    playWarningBeep(3);
    logSecurityEventToFirebase("Engine Start Blocked - WiFi Timeout");
    return;
  }

  // ✅ 2. Helmet Security Check
  if (!helmetOK) {
    Serial.println("\r\n❌ ENGINE START BLOCKED - HELMET NOT CONNECTED!");
    Serial.printf("💡 helmetConnected=%s | Last seen: %lu ms ago\r\n",
                  helmetConnected ? "true" : "false", timeSinceHelmet);
    digitalWrite(relayPin, RELAY_ENGINE_OFF);
    playWarningBeep(2);
    logSecurityEventToFirebase("Engine Start Blocked - Helmet Not Connected");
    return;
  }

  // ✅ 3. Alcohol Safety Check
  if (!alcoholOK) {
    Serial.println("\r\n❌ ENGINE START BLOCKED - ALCOHOL DETECTED!");
    if (autoEngineControl) engineStartRequested = true;
    digitalWrite(relayPin, RELAY_ENGINE_OFF);
    playWarningBeep(3);
    logSecurityEventToFirebase("Engine Start Blocked - Alcohol Detected");
    return;
  }

  // ✅ 4. Crash Safety Check
  if (!crashOK) {
    Serial.println("\r\n❌ ENGINE START BLOCKED - CRASH DETECTED!");
    digitalWrite(relayPin, RELAY_ENGINE_OFF);
    playWarningBeep(4);
    logSecurityEventToFirebase("Engine Start Blocked - Crash Detected");
    return;
  }

  Serial.println("\r\n✅ Starting engine...");

  // Ignition relay wired to key switch:
  // Set RELAY_ENGINE_ON (HIGH) → ignition circuit complete → engine runs.
  digitalWrite(relayPin, RELAY_ENGINE_ON);
  starterActive = false;  // No starter timeout needed — relay stays ON
  Serial.printf("✅ Ignition relay ON (GPIO %d = HIGH) — stays ON while engine runs\r\n", relayPin);

  engineRunning = true;
  engineStartRequested = false;
  
  // ✅ NEW: Start trip tracking
  startTrip();
  
  sendLiveToFirebase();
  
  if (antiTheftArmed) {
    antiTheftArmed = false;
    antiTheftEnabled = false;
    theftDetectionCount = 0;
    stopSiren();
    Serial.println("[ANTI-THEFT] 🔓 Disarmed");
  }
}

void stopEngine() {
  Serial.println("\r\n🛑 Stopping engine...");

  // Set relay RELAY_ENGINE_OFF (LOW) → ignition circuit cut.
  // Engine stops immediately even if physical key is still ON.
  digitalWrite(relayPin, RELAY_ENGINE_OFF);
  engineRunning = false;
  starterActive = false;

  Serial.printf("🛑 Ignition relay OFF (GPIO %d = LOW) — ignition cut\r\n", relayPin);

  endTrip();
  sendLiveToFirebase();

  engineOffTime = millis();
  antiTheftEnabled = true;
  antiTheftArmed = false;
  Serial.println("[ANTI-THEFT] 🛡️ Will arm in 10 seconds...");
}

// checkStarterTimeout() — not used for ignition relay.
// The relay stays ON (LOW) the entire time the engine is running.
// Only stopEngine() or triggerSecurityShutdown() sets it HIGH.
void checkStarterTimeout() {
  // No-op for ignition relay wiring.
  // (Kept so loop() call compiles without changes.)
}

void sendCrashToFirebase(float impact, float roll) {
  if (WiFi.status() != WL_CONNECTED) return;

  uint64_t timestamp = getEpochTimestamp();
  
  String locationStr = "No GPS";
  if (gps.location.isValid()) {
    locationStr = "https://maps.google.com/?q=" + String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
  } else if (lastValidLat != 0.0 && lastValidLng != 0.0) {
    locationStr = "https://maps.google.com/?q=" + String(lastValidLat, 6) + "," + String(lastValidLng, 6) + " (Last Known)";
  }

  StaticJsonDocument<256> doc;
  doc["timestamp"] = timestamp;
  doc["impactStrength"] = impact;
  doc["roll"] = currentRoll;
  doc["pitch"] = currentPitch;
  doc["leanAngle"] = abs(roll);
  doc["hasGPS"] = gps.location.isValid() || (lastValidLat != 0.0 && lastValidLng != 0.0);
  doc["type"] = "crash";
  doc["severity"] = impact > 3.0 ? "severe" : "moderate";
  
  if (gps.location.isValid()) {
    doc["lat"] = gps.location.lat();
    doc["lng"] = gps.location.lng();
    doc["locationLat"] = gps.location.lat();
    doc["locationLng"] = gps.location.lng();
    doc["gpsSource"] = "module";
  } else if (lastValidLat != 0.0 && lastValidLng != 0.0) {
    doc["lat"] = lastValidLat;
    doc["lng"] = lastValidLng;
    doc["locationLat"] = lastValidLat;
    doc["locationLng"] = lastValidLng;
    doc["gpsSource"] = "last_known";
  } else {
    doc["gpsSource"] = "none";
  }
  
  String payload;
  serializeJson(doc, payload);
  
  // Write to crashes path (for map display)
  HTTPClient http;
  http.setTimeout(2500);
  http.begin(firebaseHost + crashPath);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(payload);
  if (code == HTTP_CODE_OK) {
    Serial.println("[FIREBASE] ✓ Crash event logged to /crashes");
  } else {
    Serial.printf("[FIREBASE] ✗ Crash event failed: %d\r\n", code);
  }
  http.end();

  // ✅ Also write to /alerts so both dashboards show the alert card
  StaticJsonDocument<256> alertDoc;
  alertDoc["timestamp"] = timestamp;
  alertDoc["type"] = "crash";
  alertDoc["message"] = "🚨 CRASH DETECTED!";
  alertDoc["details"] = "Impact: " + String(impact, 1) + "g | Lean: " + String(abs(roll), 1) + "deg | " + locationStr;
  alertDoc["time"] = String(millis() / 1000) + "s uptime";
  alertDoc["severity"] = impact > 3.0 ? "severe" : "moderate";

  String alertPayload;
  serializeJson(alertDoc, alertPayload);

  HTTPClient http2;
  http2.setTimeout(2500);
  String alertsPath = "/helmet_public/" + userUID + "/alerts.json?auth=" + firebaseAuth;
  http2.begin(firebaseHost + alertsPath);
  http2.addHeader("Content-Type", "application/json");
  int alertCode = http2.POST(alertPayload);
  if (alertCode == HTTP_CODE_OK) {
    Serial.println("[FIREBASE] ✓ Crash alert written to /alerts");
  } else {
    Serial.printf("[FIREBASE] ✗ Crash alert to /alerts failed: %d\r\n", alertCode);
  }
  http2.end();
}

void sendLiveToFirebase() {
  if (WiFi.status() != WL_CONNECTED) return;

  uint64_t timestamp = getEpochTimestamp();

  StaticJsonDocument<768> doc;
  doc["engineRunning"] = engineRunning;
  doc["timestamp"]     = timestamp;

  if (MPU6050_ENABLED) {
    doc["mpu6050"]["accelX"]     = accel.acceleration.x;
    doc["mpu6050"]["accelY"]     = accel.acceleration.y;
    doc["mpu6050"]["accelZ"]     = accel.acceleration.z;
    doc["mpu6050"]["totalAccel"] = currentTotalAccel;
    doc["mpu6050"]["roll"]       = currentRoll;
    doc["mpu6050"]["pitch"]      = currentPitch;
    doc["mpu6050"]["leanAngle"]  = currentLeanAngle;
    doc["mpu6050"]["enabled"]    = true;
  } else {
    doc["mpu6050"]["accelX"]     = 0.0;
    doc["mpu6050"]["accelY"]     = 0.0;
    doc["mpu6050"]["accelZ"]     = 9.8;
    doc["mpu6050"]["totalAccel"] = currentTotalAccel;
    doc["mpu6050"]["roll"]       = currentRoll;
    doc["mpu6050"]["pitch"]      = 0.0;
    doc["mpu6050"]["leanAngle"]  = 0.0;
    doc["mpu6050"]["enabled"]    = false;
  }

  doc["crashDetected"]    = crashDetected;
  doc["alcoholDetected"]  = alcoholDetected;
  doc["autoEngineControl"]= autoEngineControl;
  doc["antiTheftArmed"]   = antiTheftArmed;
  doc["vibrationSensor"]  = digitalRead(vibrationSensorPin);
  doc["relayStatus"]      = (digitalRead(relayPin) == RELAY_ENGINE_ON) ? "ON" : "OFF";

  bool hasFreshGpsLock = gps.location.isValid() && gps.location.age() < 5000 &&
                         (gps.location.lat() != 0.0 || gps.location.lng() != 0.0);
  if (hasFreshGpsLock) {
    lastValidLat = gps.location.lat();
    lastValidLng = gps.location.lng();
    doc["locationLat"] = gps.location.lat();
    doc["locationLng"] = gps.location.lng();
    doc["speed"]       = currentSpeed;
    doc["gpsValid"]    = true;
    doc["gpsSource"]   = "module";
  } else {
    // Do NOT overwrite locationLat, locationLng, or speed when NEO-6M has no fix
    // so Phone GPS Auto-Fallback speed & coordinates remain intact on /live!
    doc["gpsValid"]    = false;
    if (!engineRunning) {
      doc["speed"]     = 0.0;
    }
  }
  // Always send satellite count, HDOP precision, and chars processed for diagnostics
  doc["gpsSatellites"]     = gps.satellites.isValid() ? (int)gps.satellites.value() : 0;
  doc["gpsHdop"]           = gps.hdop.isValid() ? (gps.hdop.hdop()) : 0.0;
  doc["gpsCharsProcessed"] = (int)gps.charsProcessed();

  String payload;
  serializeJson(doc, payload);

  HTTPClient http;
  http.setReuse(true);
  http.setTimeout(500);  // Fast timeout
  http.begin(firebaseHost + livePath);
  http.addHeader("Content-Type", "application/json");
  // Use PATCH instead of PUT so Phone GPS fallback fields are preserved when NEO-6M has no lock
  http.PATCH(payload);
  http.end();

  // Update engineControl path (lightweight — just engine state)
  StaticJsonDocument<64> engineDoc;
  engineDoc["engineRunning"] = engineRunning;
  engineDoc["timestamp"]     = timestamp;
  String enginePayload;
  serializeJson(engineDoc, enginePayload);

  HTTPClient http2;
  http2.setReuse(true);
  http2.setTimeout(500);
  String enginePath = "/" + userUID + "/engineControl.json?auth=" + firebaseAuth;
  http2.begin(firebaseHost + enginePath);
  http2.addHeader("Content-Type", "application/json");
  http2.PATCH(enginePayload);
  http2.end();
}

void connectToWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.println("\r\n[WIFI] Connecting...");

  // Persistent mode + auto-reconnect
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);  // Max TX power for better range/stability
  WiFi.begin(ssid, password);

  // Wait up to 15 seconds with progress dots
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\r\n[WIFI] ✅ Connected!");
    Serial.printf("[WIFI] IP: %s | RSSI: %d dBm\r\n",
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
    // Synchronize real-time clock via NTP
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    Serial.println("[TIME] ✓ NTP clock sync initialized");
    lastWiFiConnected  = millis();
    lastWiFiConnection = millis();
    lastFirebaseSuccess = millis();
    wifiDisconnectedTime = 0;
    emergencyShutdownTriggered = false;
  } else {
    Serial.println("\r\n[WIFI] ❌ Failed — will retry automatically");
  }
}

void checkAlcoholStatus() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.setReuse(true);
  http.setTimeout(1200);  // 1.2s timeout — reliable over HTTPS
  http.begin(firebaseHost + alcoholPath);

  int httpCode = http.GET();

  if (httpCode != HTTP_CODE_OK) {
    // Don't spam Serial on every failed read — only log occasionally
    static unsigned long lastFailLog = 0;
    if (millis() - lastFailLog > 5000) {
      Serial.printf("[ALCOHOL] HTTP %d\r\n", httpCode);
      lastFailLog = millis();
    }
    http.end();
    return;
  }

  String response = http.getString();
  http.end();

  // Null / empty response — treat as Safe
  if (response == "null" || response.length() <= 2) {
    if (alcoholDetected) {
      Serial.println("[ALCOHOL] Cleared (no data)");
      alcoholDetected = false;
    }
    return;
  }

  bool currentAlcoholState = false;
  int  sensorValue = 0;

  // ── Unconditionally extract numeric sensorValue ───────────────────────────
  int idx = response.indexOf("\"sensorValue\":");
  if (idx == -1) idx = response.indexOf("sensorValue");
  if (idx != -1) {
    int s = response.indexOf(":", idx) + 1;
    while (s < (int)response.length() && (response[s] == ' ' || response[s] == '"')) s++;
    int e = response.indexOf(",", s);
    if (e == -1) e = response.indexOf("}", s);
    if (e > s) sensorValue = response.substring(s, e).toInt();
  }

  // ── Determine Danger status from helmet boolean, status, or raw value ─────
  if (response.indexOf("\"detected\":true") != -1 ||
      response.indexOf("\"status\":\"Danger\"") != -1 ||
      response.indexOf("\"status\":\"danger\"") != -1 ||
      response.indexOf("\"status\":\"DANGER\"") != -1 ||
      (sensorValue >= 1500 && sensorValue > 0) ||
      (sensorValue >= 600 && sensorValue > 0 && response.indexOf("\"detected\":false") == -1)) {
    currentAlcoholState = true;
  } else {
    currentAlcoholState = false;
  }

  // ── Update state and log transition ───────────────────────────────────────
  if (currentAlcoholState != alcoholDetected) {
    alcoholDetected = currentAlcoholState;
    Serial.printf("[ALCOHOL] >>> %s <<< (Value: %d)\r\n", alcoholDetected ? "DANGER DETECTED" : "CLEARED", sensorValue);
  }

  // Cut engine immediately — no guard, no delay
  if (alcoholDetected && engineRunning) {
    Serial.printf("[ALCOHOL] 🚨 DANGER (Value: %d) — Cutting ignition NOW!\r\n", sensorValue);
    triggerAlcoholShutdown();
  }

  // Status log every 3 seconds
  static unsigned long lastLog = 0;
  if (millis() - lastLog > 3000) {
    Serial.printf("[ALCOHOL] %s | Value:%d\r\n",
                  alcoholDetected ? "DANGER" : "safe", sensorValue);
    lastLog = millis();
  }
}

void triggerAlcoholShutdown() {
  Serial.println("\r\n🚨 ALCOHOL - EMERGENCY SHUTDOWN!");

  // Cut ignition immediately
  digitalWrite(relayPin, RELAY_ENGINE_OFF);
  engineRunning = false;
  starterActive = false;
  Serial.printf("🛑 Ignition relay OFF (GPIO %d = LOW) — ignition cut\r\n", relayPin);

  // End trip session
  endTrip();

  // Send live update so dashboard sees engineRunning = false immediately
  sendLiveToFirebase();

  // Sync STOP command to engineControl path in Firebase
  if (WiFi.status() == WL_CONNECTED) {
    StaticJsonDocument<128> stopDoc;
    stopDoc["command"] = "STOP";
    stopDoc["stopButton"] = true;
    stopDoc["startButton"] = false;
    stopDoc["engineRunning"] = false;
    String stopPayload;
    serializeJson(stopDoc, stopPayload);

    HTTPClient httpStop;
    httpStop.setTimeout(1000);
    httpStop.begin(firebaseHost + "/" + userUID + "/engineControl.json?auth=" + firebaseAuth);
    httpStop.addHeader("Content-Type", "application/json");
    httpStop.PATCH(stopPayload);
    httpStop.end();
  }

  // ✅ SMS alert to all emergency contacts
  String location = "Location unavailable";
  if (gps.location.isValid()) {
    location = "https://maps.google.com/?q=" + String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
  }
  String alcoholMsg = "VIGILERT ALCOHOL ALERT!\n"
                      "Alcohol detected! Engine shut off.\n"
                      "Loc: " + location;
  Serial.println("[ALCOHOL] 📱 Sending SMS to emergency contacts...");
  sendSMSToAllContacts(alcoholMsg, "alcohol");

  // ✅ Write to /alerts so BOTH dashboards show the alert card immediately
  if (WiFi.status() == WL_CONNECTED) {
    uint64_t timestamp = getEpochTimestamp();
    if (timestamp == 0) timestamp = 1746057600000ULL + (uint64_t)millis();
    StaticJsonDocument<256> alertDoc;
    alertDoc["timestamp"] = timestamp;
    alertDoc["type"] = "alcohol";
    alertDoc["message"] = "⚠️ Alcohol Detected - Engine Shutdown!";
    alertDoc["details"] = "Alcohol detected on rider. Engine shut off automatically. Location: " + location;
    alertDoc["severity"] = "high";

    String alertPayload;
    serializeJson(alertDoc, alertPayload);

    HTTPClient http;
    String alertsPath = "/helmet_public/" + userUID + "/alerts.json?auth=" + firebaseAuth;
    http.begin(firebaseHost + alertsPath);
    http.addHeader("Content-Type", "application/json");
    int alertCode = http.POST(alertPayload);
    if (alertCode == HTTP_CODE_OK) {
      Serial.println("[FIREBASE] ✓ Alcohol alert written to /alerts");
    } else {
      Serial.printf("[FIREBASE] ✗ Alcohol /alerts write failed: %d\r\n", alertCode);
    }
    http.end();
  }

  // Siren alert — non-blocking
  startSiren();
}

void printSystemStatus() {
  Serial.println("\r\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.println("🔍 SYSTEM STATUS");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.printf("Helmet: %s\r\n", helmetConnected ? "CONNECTED ✅" : "DISCONNECTED ❌");
  Serial.printf("Relay: GPIO %d = %d (%s)\r\n", relayPin, digitalRead(relayPin), 
                (digitalRead(relayPin) == RELAY_ENGINE_ON) ? "ON" : "OFF");
  Serial.printf("Engine: %s\r\n", engineRunning ? "RUNNING" : "STOPPED");
  Serial.printf("Crash: %s\r\n", crashDetected ? "YES" : "NO");
  Serial.printf("Alcohol: %s\r\n", alcoholDetected ? "YES" : "NO");
  Serial.printf("Auto Control: %s\r\n", autoEngineControl ? "ON" : "OFF");
  Serial.printf("Anti-Theft: %s\r\n", antiTheftArmed ? "ARMED" : "DISARMED");
  Serial.printf("WiFi: %s\r\n", WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
}

void handleDashboardButton() {
  unsigned long now = millis();
  // Fast: button poll every BUTTON_CHECK_INTERVAL (150ms)
  if (now - lastButtonCheck >= BUTTON_CHECK_INTERVAL) {
    checkDashboardButton();
    lastButtonCheck = now;
  }
  // Slow: autoMode check every AUTO_MODE_CHECK_INTERVAL (5s)
  if (now - lastAutoModeCheck >= AUTO_MODE_CHECK_INTERVAL) {
    checkAutoMode();
    lastAutoModeCheck = now;
  }
}

void checkDashboardButton() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.setTimeout(1200);
  String engineControlPath = "/" + userUID + "/engineControl.json?auth=" + firebaseAuth;
  http.begin(firebaseHost + engineControlPath);

  int httpCode = http.GET();

  if (httpCode == HTTP_CODE_OK) {
    String response = http.getString();
    http.end();

    // Check for explicit commands or button states
    bool hasStartCmd = (response.indexOf("\"command\":\"START\"") != -1) ||
                       (response.indexOf("\"startButton\":true") != -1 && !engineRunning);
    bool hasSilenceCmd = (response.indexOf("\"command\":\"SILENCE_ALARM\"") != -1) ||
                         (response.indexOf("\"muteBuzzer\":true") != -1) ||
                         (response.indexOf("\"command\":\"DISMISS_ALARM\"") != -1);
    bool hasStopCmd  = (response.indexOf("\"command\":\"STOP\"") != -1) ||
                       (response.indexOf("\"stopButton\":true") != -1) ||
                       (response.indexOf("\"startButton\":true") != -1 && engineRunning);

    if (hasSilenceCmd) {
      Serial.println("\r\n🔕 [DASHBOARD] ANTI-THEFT DISMISSED / MUTE ALARM COMMAND RECEIVED!");
      Serial.println("[DASHBOARD] 🛑 Turning OFF motorcycle buzzer immediately...");
      stopSiren();
      consecutiveVibrations = 0;
      lastTheftAlert = millis();    // Refresh cooldown
      clearDashboardButton();
      // Reset settle timer & flush any ISR pulses generated during the HTTP PATCH call
      lastSirenStopTime = millis();
      noInterrupts();
      isrPulseCount = 0;
      interrupts();
    }
    else if (hasStopCmd && engineRunning) {
      Serial.println("\r\n🛑 [DASHBOARD] STOP ENGINE COMMAND RECEIVED!");
      stopEngine();
      clearDashboardButton();
    }
    else if (hasStartCmd && !engineRunning) {
      Serial.println("\r\n⚡ [DASHBOARD] START ENGINE COMMAND RECEIVED!");

      // Auto-clear crash alert if vehicle is currently sitting upright
      if (crashDetected && currentLeanAngle < 30.0 && currentTotalAccel < 15.0) {
        crashDetected = false;
        Serial.println("[ENGINE] ✓ Vehicle is upright — auto-cleared previous crash alert!");
      }

      // Safety checks
      if (alcoholDetected) {
        Serial.println("[ENGINE] ❌ Start blocked: Alcohol detected!");
        playWarningBeep(3);
        clearDashboardButton();
        return;
      }
      if (crashDetected) {
        Serial.println("[ENGINE] ❌ Start blocked: Crash alert active!");
        playWarningBeep(4);
        clearDashboardButton();
        return;
      }

      // START ENGINE: Relay GPIO HIGH = ON
      digitalWrite(relayPin, RELAY_ENGINE_ON);
      engineRunning = true;
      engineStartRequested = false;
      starterActive = false;
      if (antiTheftArmed) {
        antiTheftArmed = false;
        antiTheftEnabled = false;
        theftDetectionCount = 0;
        stopSiren();
      }
      playConfirmBeep();
      Serial.printf("✅ Ignition relay ON (GPIO %d = HIGH) — engine running\r\n", relayPin);
      clearDashboardButton();
      sendLiveToFirebase();
    }
  } else {
    http.end();
  }
}

void checkAutoMode() {
  // ── Slow path: autoMode (checked every 5s, not every poll) ───────────────
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.setTimeout(1000);
  String autoModePath = "/" + userUID + "/engineControl/autoMode.json?auth=" + firebaseAuth;
  http.begin(firebaseHost + autoModePath);

  int autoCode = http.GET();
  if (autoCode == HTTP_CODE_OK) {
    String autoResponse = http.getString();
    bool dashboardAutoMode = (autoResponse.indexOf("true") != -1);
    if (dashboardAutoMode != autoEngineControl) {
      autoEngineControl = dashboardAutoMode;
      Serial.printf("[ENGINE] Auto control: %s\r\n", autoEngineControl ? "ON" : "OFF");
    }
  }
  http.end();
}

void clearDashboardButton() {
  HTTPClient http;
  http.setTimeout(1200);
  String engineControlPath = "/" + userUID + "/engineControl.json?auth=" + firebaseAuth;
  http.begin(firebaseHost + engineControlPath);
  http.addHeader("Content-Type", "application/json");

  // Reset command and button flags in Firebase so they don't re-trigger
  int code = http.PATCH("{\"command\":\"NONE\",\"startButton\":false,\"stopButton\":false,\"muteBuzzer\":false}");
  if (code == HTTP_CODE_OK) {
    Serial.println("[DASHBOARD] ✓ Engine command cleared in Firebase");
  } else {
    Serial.printf("[DASHBOARD] ⚠️ clearDashboardButton HTTP %d\r\n", code);
  }
  http.end();
  lastDashboardButtonState = false;
}

// ✅ MODIFIED: Monitor physical key switch with security override
// ✅ REMOVED: Physical key monitoring functions (not needed for basic dual relay system)
// The dual relay system works without monitoring the physical key position
// Security is enforced by cutting power through the ignition relay

// ✅ ENHANCED: Comprehensive security system with 5-second timeouts
void checkComprehensiveSecurity() {
  if (!securitySystemActive) return;

  unsigned long currentTime = millis();

  // 1. WiFi timeout � lastWiFiConnected is updated every loop when connected
  //    AND on every successful heartbeat. Only flag after first connection.
  unsigned long timeSinceWiFi = (lastWiFiConnected > 0)
                                  ? (currentTime - lastWiFiConnected)
                                  : 0;
  bool wifiTimeout = (lastWiFiConnected > 0) && (timeSinceWiFi > WIFI_TIMEOUT);

  // 2. Helmet check � use helmetConnected boolean directly.
  //    checkHelmetConnection() sets this to false when helmet is off.
  //    Only skip on boot (lastHelmetUpdateTime==0 AND never connected).
  //    Once we have seen the helmet, !helmetConnected = violation.
  bool helmetSeen = (lastHelmetUpdateTime > 0) || helmetConnected;
  bool helmetTimeout = engineRunning && helmetSeen && !helmetConnected;

  bool securityViolation = wifiTimeout || helmetTimeout;

  if (SECURITY_SHUTDOWNS_ENABLED && securityViolation && engineRunning) {
    Serial.println("\r\n?????? SECURITY VIOLATION � AUTO SHUTDOWN! ??????");
    if (wifiTimeout)   Serial.printf("?? WiFi TIMEOUT: %lu ms (>%lu ms)\r\n", timeSinceWiFi, WIFI_TIMEOUT);
    if (helmetTimeout) Serial.println("[SECURITY] HELMET DISCONNECTED � shutdown triggered");
    triggerSecurityShutdown("Security Violation");
  }

  systemInSecureMode = securityViolation;

  // Debug every 5 seconds
  static unsigned long lastSecurityDebug = 0;
  if (currentTime - lastSecurityDebug > 5000) {
    Serial.printf("[SECURITY] WiFi:%s(%lums) Helmet:%s Engine:%s\r\n",
                  wifiTimeout ? "TIMEOUT" : "OK", timeSinceWiFi,
                  helmetConnected ? "CONN" : "DISC",
                  engineRunning ? "RUNNING" : "STOPPED");
    lastSecurityDebug = currentTime;
  }
}
// ✅ NEW: Security shutdown with detailed logging
void triggerSecurityShutdown(String reason) {
  Serial.println("\r\n🚨 SECURITY SHUTDOWN INITIATED 🚨");
  Serial.println("Reason: " + reason);

  // Cut ignition immediately
  digitalWrite(relayPin, RELAY_ENGINE_OFF);
  engineRunning = false;
  starterActive = false;

  endTrip();

  Serial.printf("🛑 Ignition relay OFF (GPIO %d = LOW) — engine cut\r\n", relayPin);

  startSiren();
  logSecurityEventToFirebase(reason);
}

// ✅ SECURITY: WiFi Watchdog — cuts engine if WiFi drops while engine is running
void checkWiFiWatchdog() {
  unsigned long currentTime = millis();
  bool wifiConnected = (WiFi.status() == WL_CONNECTED);

  // ── Startup WiFi check ────────────────────────────────────────────────────
  if (!startupWiFiCheckComplete) {
    unsigned long timeSinceBoot = currentTime - deviceBootTime;

    if (wifiConnected) {
      startupWiFiCheckComplete = true;
      lastWiFiConnected = currentTime;
      Serial.printf("\r\n[STARTUP] ✅ WiFi connected in %lu ms\r\n", timeSinceBoot);
    } else if (timeSinceBoot >= STARTUP_WIFI_TIMEOUT && !startupShutdownTriggered) {
      startupShutdownTriggered = true;
      startupWiFiCheckComplete = true;

      Serial.println("\r\n[STARTUP] WiFi FAILED � cutting engine power!");
      if (SECURITY_SHUTDOWNS_ENABLED) {
        digitalWrite(ignitionRelayPin, RELAY_ENGINE_OFF);
        digitalWrite(relayPin, RELAY_ENGINE_OFF);
        engineRunning = false;
        startSiren();
      } else {
        Serial.println("[STARTUP] SECURITY_SHUTDOWNS_ENABLED=false � engine kept running");
      }
      Serial.println("[STARTUP] Connect to WiFi and restart device");
    } else {
      static unsigned long lastStartupWarning = 0;
      if (currentTime - lastStartupWarning >= 1000) {
        Serial.printf("[STARTUP] ⏳ Waiting for WiFi... (%lu ms remaining)\r\n",
                      STARTUP_WIFI_TIMEOUT - timeSinceBoot);
        lastStartupWarning = currentTime;
      }
    }
    return; // Don't run watchdog until startup check is done
  }

  // ── Runtime WiFi watchdog ─────────────────────────────────────────────────
  // Triggers whenever WiFi drops — whether engine is running or parked
  if (wifiConnected) {
    lastWiFiConnected = currentTime;
    wifiDisconnectedTime = 0;
    emergencyShutdownTriggered = false;
    wifiDisconnectionAlertSent = false;  // Reset alert flag
  } else {
    if (wifiDisconnectedTime == 0) {
      wifiDisconnectedTime = currentTime;
      Serial.printf("\r\n⚠️ [WIFI WATCHDOG] WiFi LOST — alert at %lu s, shutdown at %lu s\r\n",
                    WIFI_WATCHDOG_ALERT_TIME / 1000,
                    WIFI_WATCHDOG_TIMEOUT / 1000);
    }

    unsigned long disconnectedDuration = currentTime - wifiDisconnectedTime;

    // ✅ FIXED: Send alert at 5 seconds
    if (disconnectedDuration >= WIFI_WATCHDOG_ALERT_TIME && !wifiDisconnectionAlertSent) {
      wifiDisconnectionAlertSent = true;
      Serial.println("\r\n⚠️ [WIFI WATCHDOG] 5-SECOND ALERT - WiFi still disconnected!");
      
      // Log to Firebase if possible (may fail if WiFi is down)
      logSecurityEventToFirebase("WiFi Disconnection Alert - 5 seconds");
      
      // Warning beep pattern
      playWarningBeep(3);
    }

    // ✅ FIXED: Shutdown at 10 seconds (was 3 seconds)
    if (disconnectedDuration >= WIFI_WATCHDOG_TIMEOUT && !emergencyShutdownTriggered) {
      emergencyShutdownTriggered = true;
      Serial.println("\r\n🚨 [WIFI WATCHDOG] 10-SECOND TIMEOUT — cutting engine power!");

      if (SECURITY_SHUTDOWNS_ENABLED) {
        digitalWrite(ignitionRelayPin, RELAY_ENGINE_OFF);
        digitalWrite(relayPin, RELAY_ENGINE_OFF);
        engineRunning = false;
        startSiren();
      } else {
        Serial.println("[WIFI WATCHDOG] ⚠️ SECURITY_SHUTDOWNS_ENABLED=false — engine kept running");
      }

      Serial.println("[WIFI WATCHDOG] 💡 Reconnect WiFi to restore operation");
    }

    // Warning beep every 2 seconds while disconnected (before shutdown)
    static unsigned long lastWarningBeep = 0;
    if (!emergencyShutdownTriggered && currentTime - lastWarningBeep >= 2000) {
      tone(buzzerPin, 1000);  // Short 80ms pip — non-blocking
      lastWarningBeep = currentTime;
      Serial.printf("[WIFI WATCHDOG] ⚠️ Shutdown in %lu ms...\r\n",
                    WIFI_WATCHDOG_TIMEOUT - disconnectedDuration);
    }
  }

  // Status log every 5 seconds
  static unsigned long lastWatchdogStatus = 0;
  if (currentTime - lastWatchdogStatus >= 5000) {
    Serial.printf("[WIFI WATCHDOG] %s | Engine:%s | Siren:%s\r\n",
                  wifiConnected ? "WiFi OK ✅" : "WiFi LOST ❌",
                  engineRunning ? "RUNNING" : "STOPPED",
                  buzzerMode == BUZZER_SIREN ? "ON" : "OFF");
    lastWatchdogStatus = currentTime;
  }
}

void checkHelmetConnection() {
  static String        lastSuffix           = "";
  static unsigned long lastAdvTime          = 0;
  static bool          initialized          = false;
  static int           consecutiveFailures  = 0;
  static int           httpFailures         = 0;

  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.setTimeout(2500);  // Allow up to 2.5s for Firebase response
  String helmetPath = firebaseHost + "/helmet_public/" + userUID + "/devices/helmet.json?auth=" + firebaseAuth;
  http.begin(helmetPath);
  int httpCode = http.GET();
  unsigned long now = millis();

  if (httpCode == HTTP_CODE_OK) {
    httpFailures = 0;
    String response = http.getString();
    http.end();

    String suffix = "";
    int idx = response.indexOf("\"lastHeartbeat\":");
    if (idx != -1) {
      int s = idx + 16;
      while (s < (int)response.length() && (response[s] == ' ' || response[s] == '"')) s++;
      int e = s;
      while (e < (int)response.length() && response[e] >= '0' && response[e] <= '9') e++;
      if (e > s) {
        String hbStr = response.substring(s, e);
        suffix = hbStr.length() >= 6 ? hbStr.substring(hbStr.length() - 6) : hbStr;
      }
    }

    if (suffix.length() == 0) {
      bool on = (response.indexOf("\"status\":\"On\"") != -1);
      if (on) {
        lastHelmetUpdateTime = now;
        consecutiveFailures = 0;
        if (!helmetConnected) { helmetConnected = true; Serial.println("[HELMET] Connected"); }
      } else if (helmetConnected) {
        consecutiveFailures++;
        if (consecutiveFailures >= 3) {
          Serial.println("[HELMET] Status Off - disconnected");
          helmetConnected = false;
          lastHelmetUpdateTime = 0;
          if (engineRunning) {
            Serial.println("[HELMET] Cutting relay - status Off");
            digitalWrite(relayPin, RELAY_ENGINE_OFF);
            engineRunning = false;
            endTrip();
            startSiren();
          }
        }
      }
      return;
    }

    if (!initialized) {
      lastSuffix   = suffix;
      lastAdvTime  = now;
      initialized  = true;
      lastHelmetUpdateTime = now;
      consecutiveFailures = 0;
      Serial.printf("[HELMET] First read suffix: %s\r\n", suffix.c_str());
      return;
    }

    if (suffix != lastSuffix) {
      lastSuffix   = suffix;
      lastAdvTime  = now;
      lastHelmetUpdateTime = now;
      consecutiveFailures = 0;
      helmetStatusForcedOff = false;
      if (!helmetConnected) {
        Serial.println("[HELMET] Connected - heartbeat advancing");
        helmetConnected = true;
      }
    } else {
      unsigned long frozen = now - lastAdvTime;
      if (frozen > HELMET_TIMEOUT) {
        consecutiveFailures++;
        if (helmetConnected && consecutiveFailures >= 3) {
          Serial.printf("[HELMET] Frozen %lu ms (strikes: %d) - DISCONNECTED\r\n", frozen, consecutiveFailures);
          helmetConnected = false;
          lastHelmetUpdateTime = 0;
          if (engineRunning) {
            Serial.println("[HELMET] Cutting relay - heartbeat frozen");
            digitalWrite(relayPin, RELAY_ENGINE_OFF);
            engineRunning = false;
            endTrip();
            startSiren();
          }
        }
      } else {
        lastHelmetUpdateTime = now;
        consecutiveFailures = 0;
      }
    }

  } else {
    http.end();
    httpFailures++;
    unsigned long sinceLastOK = (lastHelmetUpdateTime > 0) ? (now - lastHelmetUpdateTime) : now;
    if (sinceLastOK > HELMET_TIMEOUT && httpFailures >= 4 && helmetConnected) {
      Serial.printf("[HELMET] HTTP %d for %lu ms (fails: %d) - DISCONNECTED\r\n", httpCode, sinceLastOK, httpFailures);
      helmetConnected = false;
      lastHelmetUpdateTime = 0;
      if (engineRunning) {
        Serial.println("[HELMET] Cutting relay - HTTP timeout");
        digitalWrite(relayPin, RELAY_ENGINE_OFF);
        engineRunning = false;
        endTrip();
        startSiren();
      }
    } else {
      static unsigned long lastFailLog = 0;
      if (now - lastFailLog > 3000) {
        Serial.printf("[HELMET] HTTP %d | No OK for %lu ms (failures: %d)\r\n", httpCode, sinceLastOK, httpFailures);
        lastFailLog = now;
      }
    }
  }

  static unsigned long lastDebug = 0;
  if (now - lastDebug >= 3000) {
    unsigned long age = (lastHelmetUpdateTime > 0) ? (now - lastHelmetUpdateTime) : 0;
    Serial.printf("[HELMET] %s | Age: %lu ms | Suffix: %s\r\n",
                  helmetConnected ? "CONNECTED" : "DISCONNECTED", age, lastSuffix.c_str());
    lastDebug = now;
  }
}

// ✅ NEW: Force helmet status to "Off" in Firebase
void forceHelmetStatusOff() {
  if (WiFi.status() != WL_CONNECTED) return;

  Serial.println("[HELMET] 📝 Updating Firebase status to 'Off'...");
  
  StaticJsonDocument<128> doc;
  doc["status"] = "Off";
  doc["lastHeartbeat"] = lastHelmetHeartbeat;  // Keep last known heartbeat
  doc["timestamp"] = lastHelmetHeartbeat;
  doc["forcedOffByMotorcycle"] = true;  // Flag to indicate this was forced
  
  String payload;
  serializeJson(doc, payload);
  
  HTTPClient http;
  String helmetPath = firebaseHost + "/helmet_public/" + userUID + "/devices/helmet.json?auth=" + firebaseAuth;
  http.begin(helmetPath);
  http.addHeader("Content-Type", "application/json");
  
  int code = http.PUT(payload);
  
  if (code == HTTP_CODE_OK) {
    Serial.println("[HELMET] ✅ Status forced to 'Off' in Firebase");
  } else {
    Serial.printf("[HELMET] ❌ Failed to update status: HTTP %d\r\n", code);
  }
  
  http.end();
}
// ✅ ENHANCED: Trip tracking functions
void startTrip() {
  Serial.println("\r\n🗺️ STARTING TRIP TRACKING");
  
  // Initialize trip data
  currentTrip.isActive = true;
  currentTrip.hasValidStart = false;
  currentTrip.startTime = 1746057600000ULL + (uint64_t)millis();
  currentTrip.maxSpeed = 0.0;
  currentTrip.totalDistance = 0.0;
  
  if (gps.location.isValid()) {
    currentTrip.fromLat = gps.location.lat();
    currentTrip.fromLng = gps.location.lng();
    currentTrip.toLat = currentTrip.fromLat;
    currentTrip.toLng = currentTrip.fromLng;
    currentTrip.hasValidStart = true;
    lastValidLat = currentTrip.fromLat;
    lastValidLng = currentTrip.fromLng;
    Serial.printf("[TRIP] 🚀 Starting at GPS: %.6f, %.6f\r\n", currentTrip.fromLat, currentTrip.fromLng);
  } else if (lastValidLat != 0.0 && lastValidLng != 0.0) {
    currentTrip.fromLat = lastValidLat;
    currentTrip.fromLng = lastValidLng;
    currentTrip.toLat = lastValidLat;
    currentTrip.toLng = lastValidLng;
    currentTrip.hasValidStart = true;
    Serial.printf("[TRIP] 🚀 Starting at Last Known GPS: %.6f, %.6f\r\n", lastValidLat, lastValidLng);
  } else {
    currentTrip.fromLat = 0.0;
    currentTrip.fromLng = 0.0;
    currentTrip.toLat = 0.0;
    currentTrip.toLng = 0.0;
    Serial.println("[TRIP] 📍 Waiting for GPS fix during ride...");
  }
}

void updateTripData() {
  if (!currentTrip.isActive || !engineRunning) return;
  
  // Check if GPS has valid location
  if (gps.location.isValid()) {
    double currentLat = gps.location.lat();
    double currentLng = gps.location.lng();
    
    // Set "From" coordinates on first valid GPS reading
    if (!currentTrip.hasValidStart) {
      currentTrip.fromLat = currentLat;
      currentTrip.fromLng = currentLng;
      currentTrip.hasValidStart = true;
      
      Serial.printf("[TRIP] 🚀 FROM: %.6f, %.6f\r\n", currentLat, currentLng);
      Serial.println("[TRIP] 📍 Trip origin set!");
    }
    
    // Always update "To" coordinates with latest valid position
    currentTrip.toLat = currentLat;
    currentTrip.toLng = currentLng;
    
    // Calculate distance if we have a previous position
    if (lastValidLat != 0.0 && lastValidLng != 0.0) {
      float distance = calculateDistance(lastValidLat, lastValidLng, currentLat, currentLng);
      currentTrip.totalDistance += distance;
    }
    
    // Update last valid position
    lastValidLat = currentLat;
    lastValidLng = currentLng;
    
    // Track maximum speed
    if (gps.speed.isValid()) {
      float speed = gps.speed.kmph();
      if (speed > currentTrip.maxSpeed) {
        currentTrip.maxSpeed = speed;
      }
    }
    
    // Debug output every 10 seconds
    static unsigned long lastTripDebug = 0;
    if (millis() - lastTripDebug > 10000) {
      Serial.printf("[TRIP] Current: %.6f, %.6f | Distance: %.2f km | Max Speed: %.1f kph\r\n",
                    currentLat, currentLng, currentTrip.totalDistance, currentTrip.maxSpeed);
      lastTripDebug = millis();
    }
  }
}

void endTrip() {
  if (!currentTrip.isActive) return;
  
  Serial.println("\r\n🏁 ENDING TRIP TRACKING");
  
  currentTrip.endTime = 1746057600000ULL + (uint64_t)millis();
  currentTrip.isActive = false;
  
  uint64_t duration = currentTrip.endTime - currentTrip.startTime;

  // If GPS acquired coordinates during the trip, use them; otherwise use last valid or fallback
  if (!currentTrip.hasValidStart && lastValidLat != 0.0 && lastValidLng != 0.0) {
    currentTrip.fromLat = lastValidLat;
    currentTrip.fromLng = lastValidLng;
    currentTrip.toLat = lastValidLat;
    currentTrip.toLng = lastValidLng;
    currentTrip.hasValidStart = true;
  }

  // Save trip if engine ran for at least 3 seconds
  if (duration >= 3000) {
    Serial.printf("[TRIP] 🚀 FROM: %.6f, %.6f\r\n", currentTrip.fromLat, currentTrip.fromLng);
    Serial.printf("[TRIP] 🏁 TO: %.6f, %.6f\r\n", currentTrip.toLat, currentTrip.toLng);
    Serial.printf("[TRIP] 📊 Distance: %.2f km | Max Speed: %.1f kph\r\n", 
                  currentTrip.totalDistance, currentTrip.maxSpeed);
    Serial.printf("[TRIP] ⏱️ Duration: %llu seconds\r\n", duration / 1000);
    
    // Save trip to Firebase
    saveTripToFirebase();
  } else {
    Serial.println("[TRIP] ⚠️ Ride duration < 3s — trip ignored");
  }
}

void saveTripToFirebase() {
  if (WiFi.status() != WL_CONNECTED) return;

  Serial.println("[TRIP] 💾 Saving trip to Firebase...");

  StaticJsonDocument<512> doc;
  doc["startTime"] = currentTrip.startTime;
  doc["endTime"]   = currentTrip.endTime;
  doc["timestamp"] = currentTrip.endTime;
  doc["duration"]  = currentTrip.endTime - currentTrip.startTime;

  // ── Coordinates using field names the dashboard expects ──────────────────
  // Dashboard reads: startLat, startLng, endLat, endLng
  doc["startLat"] = currentTrip.fromLat;
  doc["startLng"] = currentTrip.fromLng;
  doc["endLat"]   = currentTrip.toLat;
  doc["endLng"]   = currentTrip.toLng;

  // Also keep nested from/to for backwards compatibility
  doc["from"]["lat"] = currentTrip.fromLat;
  doc["from"]["lng"] = currentTrip.fromLng;
  doc["to"]["lat"]   = currentTrip.toLat;
  doc["to"]["lng"]   = currentTrip.toLng;

  // Trip statistics
  doc["distance"] = currentTrip.totalDistance;
  doc["maxSpeed"] = currentTrip.maxSpeed;
  uint64_t durationMs = currentTrip.endTime - currentTrip.startTime;
  doc["avgSpeed"] = (durationMs > 0)
    ? (currentTrip.totalDistance / (durationMs / 3600000.0))
    : 0.0;

  doc["hasGPS"]      = (currentTrip.fromLat != 0.0 && currentTrip.fromLng != 0.0);
  doc["vehicleType"] = "motorcycle";
  doc["userId"]      = userUID;
  doc["tripId"]      = String(currentTrip.startTime);

  String payload;
  serializeJson(doc, payload);

  HTTPClient http;
  String tripPath = "/helmet_public/" + userUID + "/trips.json?auth=" + firebaseAuth;
  http.begin(firebaseHost + tripPath);
  http.addHeader("Content-Type", "application/json");

  int code = http.POST(payload);
  if (code == HTTP_CODE_OK) {
    Serial.println("[TRIP] ✅ Trip saved to Firebase!");
  } else {
    Serial.printf("[TRIP] ❌ Failed to save trip: HTTP %d\r\n", code);
  }
  http.end();
}

// Calculate distance between two GPS coordinates (Haversine formula)
float calculateDistance(double lat1, double lng1, double lat2, double lng2) {
  const float R = 6371.0; // Earth's radius in kilometers
  
  float dLat = radians(lat2 - lat1);
  float dLng = radians(lng2 - lng1);
  
  float a = sin(dLat/2) * sin(dLat/2) + 
            cos(radians(lat1)) * cos(radians(lat2)) * 
            sin(dLng/2) * sin(dLng/2);
  
  float c = 2 * atan2(sqrt(a), sqrt(1-a));
  
  return R * c; // Distance in kilometers
}

// ✅ NEW: Log security events to Firebase
void logSecurityEventToFirebase(String eventType) {
  if (WiFi.status() != WL_CONNECTED) return;
  
  Serial.println("[SECURITY] 📝 Logging security event: " + eventType);
  
  uint64_t timestamp = 1746057600000ULL + (uint64_t)millis();
  
  StaticJsonDocument<256> doc;
  doc["timestamp"] = timestamp;
  doc["type"] = "security_event";
  doc["event"] = eventType;
  doc["engineRunning"] = engineRunning;
  doc["wifiConnected"] = (WiFi.status() == WL_CONNECTED);
  doc["helmetConnected"] = helmetConnected;
  doc["alcoholDetected"] = alcoholDetected;
  doc["crashDetected"] = crashDetected;
  
  // Add location if available
  if (gps.location.isValid()) {
    doc["lat"] = gps.location.lat();
    doc["lng"] = gps.location.lng();
    doc["hasGPS"] = true;
  } else {
    doc["hasGPS"] = false;
  }
  
  String payload;
  serializeJson(doc, payload);
  
  HTTPClient http;
  String securityPath = "/helmet_public/" + userUID + "/security_events.json?auth=" + firebaseAuth;
  http.begin(firebaseHost + securityPath);
  http.addHeader("Content-Type", "application/json");
  
  int code = http.POST(payload);
  
  if (code == HTTP_CODE_OK) {
    Serial.println("[SECURITY] ✅ Security event logged to Firebase");
  } else {
    Serial.printf("[SECURITY] ❌ Failed to log security event: HTTP %d\r\n", code);
  }
  
  http.end();
}

// ✅ NEW: Print comprehensive security status
void printSecurityStatus() {
  unsigned long currentTime = millis();
  unsigned long timeSinceWiFi = currentTime - lastWiFiConnected;
  unsigned long timeSinceHelmet = currentTime - lastHelmetUpdateTime;
  
  Serial.println("\r\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.println("🔒 COMPREHENSIVE SECURITY STATUS");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  
  // Security System Status
  Serial.printf("Security System: %s\r\n", securitySystemActive ? "ACTIVE 🔒" : "DISABLED ⚠️");
  Serial.printf("Secure Mode: %s\r\n", systemInSecureMode ? "ENGAGED 🚨" : "NORMAL ✅");
  
  Serial.println("\r\n📡 CONNECTIVITY STATUS:");
  Serial.printf("WiFi: %s (%lu ms ago)\r\n", 
                (timeSinceWiFi <= WIFI_TIMEOUT) ? "CONNECTED ✅" : "TIMEOUT ❌", 
                timeSinceWiFi);
  Serial.printf("WiFi Timeout Limit: %lu ms\r\n", WIFI_TIMEOUT);
  
  Serial.printf("Helmet: %s (%lu ms ago)\r\n", 
                (timeSinceHelmet <= HELMET_TIMEOUT || lastHelmetUpdateTime == 0) ? "CONNECTED ✅" : "TIMEOUT ❌", 
                timeSinceHelmet);
  Serial.printf("Helmet Timeout Limit: %lu ms\r\n", HELMET_TIMEOUT);
  
  Serial.println("\r\n🛡️ SAFETY STATUS:");
  Serial.printf("Engine: %s\r\n", engineRunning ? "RUNNING 🟢" : "STOPPED 🔴");
  Serial.printf("Alcohol: %s\r\n", alcoholDetected ? "DETECTED ❌" : "SAFE ✅");
  Serial.printf("Crash: %s\r\n", crashDetected ? "DETECTED ❌" : "NONE ✅");
  Serial.printf("Anti-Theft: %s\r\n", antiTheftArmed ? "ARMED 🛡️" : "DISARMED 🔓");
  
  Serial.println("\r\n🔑 PHYSICAL KEY STATUS:");
  Serial.println("Physical Key: Not monitored (dual relay security active)");
  Serial.printf("Key Security: %s\r\n", securitySystemActive ? "PROTECTED 🔒" : "UNPROTECTED ⚠️");
  
  Serial.println("\r\n⚡ RELAY STATUS:");
  Serial.printf("Relay GPIO %d: %d (%s)\r\n", relayPin, digitalRead(relayPin), 
                (digitalRead(relayPin) == RELAY_ENGINE_ON) ? "ON" : "OFF");
  
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  
  // Security Recommendations
  if (!securitySystemActive) {
    Serial.println("⚠️  WARNING: Security system is DISABLED!");
    Serial.println("💡 Recommendation: Enable with 'SECURITY ON' command");
  }
  
  if (timeSinceWiFi > WIFI_TIMEOUT) {
    Serial.println("⚠️  WARNING: WiFi connection timeout!");
    Serial.println("💡 Recommendation: Check WiFi network and reconnect");
  }
  
  if (timeSinceHelmet > HELMET_TIMEOUT && lastHelmetUpdateTime > 0) {
    Serial.println("⚠️  WARNING: Helmet connection timeout!");
    Serial.println("💡 Recommendation: Turn on helmet and ensure WiFi connection");
  }
  
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\r\n");
}












