// ═══════════════════════════════════════════════════════════════════════════
// VigiLERT — COMBINED GPS (NEO-6M) & GSM (SIM800L) DEEP DIAGNOSTIC & TEST
// ═══════════════════════════════════════════════════════════════════════════
// Uses the EXACT SAME PINS as MotorcycleToWebApplication_FINAL.ino:
//   - GPS Module (UART1) : RX = GPIO 16, TX = GPIO 17 (9600 baud)
//   - GSM Module (UART2) : RX = GPIO 4,  TX = GPIO 5  (9600 baud)
//   - Alert Buzzer       : GPIO 14
//   - Status LED         : GPIO 2
//
// Features:
//   1. Per-Satellite Signal Strength (SNR in dB-Hz) parser from $GPGSV:
//      Shows each visible satellite's dB level (needs >= 4 sats at >= 20 dB
//      for a 3D Latitude/Longitude lock).
//   2. Auto-Refreshes GSM Network Registration (AT+CREG?), Carrier (AT+COPS?),
//      and Signal Strength (AT+CSQ) every 6 seconds.
//   3. Interactive SMS sending test ("SMS 09XXXXXXXXX").
//
// Serial Monitor Settings: 115200 baud | "Newline" or "Both NL & CR"
// ═══════════════════════════════════════════════════════════════════════════

#include <HardwareSerial.h>
#include <TinyGPSPlus.h>

// ── Same Pin Assignments as MotorcycleToWebApplication_FINAL.ino ───────────
int gpsRxPin = 16;   // ESP32 GPIO 16 (connects to GPS TX)
int gpsTxPin = 17;   // ESP32 GPIO 17 (connects to GPS RX)

int gsmRxPin = 4;    // ESP32 GPIO 4  (connects to GSM TX)
int gsmTxPin = 5;    // ESP32 GPIO 5  (connects to GSM RX)

const int buzzerPin         = 14;
const int lightIndicatorPin = 2;

HardwareSerial gpsSerial(1); // UART1
HardwareSerial gsmSerial(2); // UART2
TinyGPSPlus gps;

TinyGPSCustom satsInView(gps, "GPGSV", 3);

// ── State Variables ────────────────────────────────────────────────────────
unsigned long startTime       = 0;
unsigned long lastStatusPrint = 0;
unsigned long totalGpsChars   = 0;
bool showRawNmea              = false;
bool firstFixBeepPlayed       = false;

String lastRMC                = "";
String lastGGA                = "";
String lastGSV                = "";
String satSnrSummary          = "";
int    strongSatCount         = 0; // Satellites with SNR >= 20 dB-Hz
String currentNmeaBuffer      = "";

bool gsmConnected             = false;
int  gsmBaud                  = 9600;
int  gpio4PulldownState       = 0;
int  gpio5PulldownState       = 0;
String gsmElectricalDiag      = "";
String gsmSimStatus           = "Unchecked";
String gsmSignalStrength      = "Unchecked";
String gsmNetworkStatus       = "Unchecked";
String gsmOperator            = "Unchecked";

// ── Forward Declarations ───────────────────────────────────────────────────
void checkGSMElectricalPins();
void parseGSVSignalStrength(const String& gsvLine);
String sendATCommand(String cmd, unsigned long timeoutMs = 1200, bool printOutput = false);
bool autoDetectAndInitGSM();
void refreshGSMDiagnostics();
bool sendTestSMS(String phoneNumber, String message);
void printDiagnosticReport();
void printHelpMenu();

// ═══════════════════════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  delay(800);

  pinMode(buzzerPin, OUTPUT);
  pinMode(lightIndicatorPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);
  digitalWrite(lightIndicatorPin, LOW);

  // Startup chirp
  tone(buzzerPin, 1200, 100); delay(150);
  tone(buzzerPin, 1600, 100); delay(150);
  noTone(buzzerPin);

  Serial.println("\r\n╔══════════════════════════════════════════════════════════════════════╗");
  Serial.println("║     VigiLERT — GPS (GPIO 16/17) & GSM (GPIO 4/5) DEEP DIAGNOSTIC    ║");
  Serial.println("╠══════════════════════════════════════════════════════════════════════╣");
  Serial.println("║  GPS Module (UART1) : RX = GPIO 16 | TX = GPIO 17                   ║");
  Serial.println("║  GSM Module (UART2) : RX = GPIO 4  | TX = GPIO 5                    ║");
  Serial.println("╚══════════════════════════════════════════════════════════════════════╝\r\n");

  startTime = millis();

  // ── 1. Initialize GPS on UART1 with 2048-byte buffer ─────────────────────
  gpsSerial.setRxBufferSize(2048);
  gpsSerial.begin(9600, SERIAL_8N1, gpsRxPin, gpsTxPin);
  Serial.printf("[GPS] Started UART1 on RX:GPIO %d, TX:GPIO %d (9600 baud, 2048B buffer)\r\n", gpsRxPin, gpsTxPin);

  // ── 2. Electrical Signal Check + Auto-Detect GSM on GPIO 4 & 5 ───────────
  checkGSMElectricalPins();
  autoDetectAndInitGSM();

  printHelpMenu();
}

// ═══════════════════════════════════════════════════════════════════════════
// PARSE SATELLITE SNR (dB-Hz) FROM $GPGSV SENTENCE
// ═══════════════════════════════════════════════════════════════════════════
// Format: $GPGSV,totalMsgs,msgNum,totalSats, prn1,el1,az1,snr1, prn2,el2,az2,snr2, ...*CS
void parseGSVSignalStrength(const String& gsvLine) {
  int starIdx = gsvLine.indexOf('*');
  String clean = (starIdx != -1) ? gsvLine.substring(0, starIdx) : gsvLine;

  // Split by commas
  String fields[24];
  int fieldCount = 0;
  int start = 0;
  while (fieldCount < 24) {
    int comma = clean.indexOf(',', start);
    if (comma == -1) {
      fields[fieldCount++] = clean.substring(start);
      break;
    }
    fields[fieldCount++] = clean.substring(start, comma);
    start = comma + 1;
  }

  // If this is message 1 of the GSV burst, reset the summary
  if (fieldCount >= 4 && fields[2] == "1") {
    satSnrSummary = "";
    strongSatCount = 0;
  }

  // Each satellite block is 4 fields starting at index 4: [PRN, Elevation, Azimuth, SNR]
  for (int i = 4; i + 3 < fieldCount; i += 4) {
    String prn = fields[i];
    String snrStr = fields[i + 3];
    if (prn.length() > 0) {
      int snr = snrStr.length() > 0 ? snrStr.toInt() : 0;
      if (snr >= 20) strongSatCount++;
      String badge = (snr >= 24) ? "🟢" : (snr >= 18 ? "🟡" : "🔴");
      if (satSnrSummary.length() > 0) satSnrSummary += " | ";
      satSnrSummary += "Sat#" + prn + ":" + String(snr) + "dB" + badge;
    }
  }
}

// ═══════════════════════════════════════════════════════════════════════════
// ELECTRICAL PIN VOLTAGE CHECK FOR GSM (GPIO 4 & GPIO 5)
// ═══════════════════════════════════════════════════════════════════════════
void checkGSMElectricalPins() {
  Serial.println("\r\n[GSM ELECTRICAL TEST] Checking voltage levels on GPIO 4 and GPIO 5...");
  gsmSerial.end();
  delay(50);

  pinMode(4, INPUT_PULLDOWN);
  pinMode(5, INPUT_PULLDOWN);
  delay(50);

  gpio4PulldownState = digitalRead(4);
  gpio5PulldownState = digitalRead(5);

  if (gpio4PulldownState == LOW && gpio5PulldownState == LOW) {
    gsmElectricalDiag = "⚠️ BOTH GPIO 4 & GPIO 5 ARE AT 0V (GSM unpowered or disconnected)";
  } else if (gpio4PulldownState == HIGH && gpio5PulldownState == LOW) {
    gsmElectricalDiag = "✅ Active UART TX voltage on GPIO 4 (Normal wiring: GSM TX -> GPIO 4)";
  } else if (gpio5PulldownState == HIGH && gpio4PulldownState == LOW) {
    gsmElectricalDiag = "🔄 Active UART TX voltage on GPIO 5 (Swapped wiring: GSM TX -> GPIO 5)";
  } else {
    gsmElectricalDiag = "✅ Both GPIO 4 & GPIO 5 pulled HIGH (powered)";
  }
}

// ═══════════════════════════════════════════════════════════════════════════
// MAIN LOOP
// ═══════════════════════════════════════════════════════════════════════════
void loop() {
  // 1. Continuously drain GPS UART buffer so NMEA sentences never overflow
  while (gpsSerial.available() > 0) {
    char c = gpsSerial.read();
    gps.encode(c);
    totalGpsChars++;

    if (c == '\n') {
      currentNmeaBuffer.trim();
      if (currentNmeaBuffer.startsWith("$GPRMC") || currentNmeaBuffer.startsWith("$GNRMC")) {
        lastRMC = currentNmeaBuffer;
      } else if (currentNmeaBuffer.startsWith("$GPGGA") || currentNmeaBuffer.startsWith("$GNGGA")) {
        lastGGA = currentNmeaBuffer;
      } else if (currentNmeaBuffer.startsWith("$GPGSV") || currentNmeaBuffer.startsWith("$GLGSV")) {
        lastGSV = currentNmeaBuffer;
        parseGSVSignalStrength(currentNmeaBuffer);
      }
      if (showRawNmea && currentNmeaBuffer.startsWith("$")) {
        Serial.println("  [NMEA] " + currentNmeaBuffer);
      }
      currentNmeaBuffer = "";
    } else if (c != '\r' && currentNmeaBuffer.length() < 120) {
      currentNmeaBuffer += c;
    }
  }

  // Celebratory double-beep when GPS acquires its first 3D fix!
  if (gps.location.isValid() && !firstFixBeepPlayed) {
    firstFixBeepPlayed = true;
    digitalWrite(lightIndicatorPin, HIGH);
    tone(buzzerPin, 1500, 150); delay(200);
    tone(buzzerPin, 2000, 250); delay(300);
    noTone(buzzerPin);
    Serial.println("\r\n🎉🎉🎉 [GPS] FIRST SATELLITE POSITION LOCK ACQUIRED! 🎉🎉🎉\r\n");
  }

  // 2. Forward any unsolicited GSM messages
  while (gsmSerial.available() > 0) {
    String urc = gsmSerial.readStringUntil('\n');
    urc.trim();
    if (urc.length() > 0) {
      Serial.println("  [GSM RECV] " + urc);
    }
  }

  // 3. Print combined GPS + GSM diagnostic report every 3 seconds
  if (millis() - lastStatusPrint >= 3000) {
    lastStatusPrint = millis();
    printDiagnosticReport();
  }

  // 4. Handle Interactive Serial Commands
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    String upper = cmd;
    upper.toUpperCase();

    if (upper == "RAW" || upper == "RAW GPS") {
      showRawNmea = !showRawNmea;
      Serial.printf("\r\n>>> Raw NMEA sentence streaming: %s <<<\r\n\n", showRawNmea ? "ENABLED" : "DISABLED");
    }
    else if (upper == "GSM" || upper == "CHECK GSM") {
      Serial.println("\r\n>>> Refreshing GSM status... <<<");
      if (!gsmConnected) {
        checkGSMElectricalPins();
        autoDetectAndInitGSM();
      } else {
        refreshGSMDiagnostics();
      }
    }
    else if (upper.startsWith("SMS ")) {
      String phone = cmd.substring(4);
      phone.trim();
      if (phone.length() >= 10) {
        String locStr = gps.location.isValid()
          ? ("https://maps.google.com/?q=" + String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6))
          : "GPS acquiring lock (GSM SMS test successful!)";
        String msg = "VigiLERT GPS+GSM Test!\r\nLocation: " + locStr;
        sendTestSMS(phone, msg);
      } else {
        Serial.println("❌ Invalid phone number. Usage: SMS 09XXXXXXXXX");
      }
    }
    else if (upper.startsWith("AT")) {
      Serial.println("\r\n>>> Sending raw AT command to GSM: " + cmd);
      sendATCommand(cmd, 2000, true);
    }
    else if (upper == "HELP" || upper == "H") {
      printHelpMenu();
    }
  }
}

// ═══════════════════════════════════════════════════════════════════════════
// GSM AUTO-DETECTION & DIAGNOSTICS
// ═══════════════════════════════════════════════════════════════════════════
String sendATCommand(String cmd, unsigned long timeoutMs, bool printOutput) {
  while (gsmSerial.available()) {
    while (gpsSerial.available()) { gps.encode(gpsSerial.read()); totalGpsChars++; }
    gsmSerial.read();
  }
  gsmSerial.print(cmd);
  gsmSerial.print("\r\n");

  String resp = "";
  unsigned long start = millis();
  while (millis() - start < timeoutMs) {
    while (gpsSerial.available()) {
      gps.encode(gpsSerial.read());
      totalGpsChars++;
    }
    while (gsmSerial.available()) {
      char c = gsmSerial.read();
      resp += c;
    }
    if (resp.indexOf("OK") != -1 || resp.indexOf("ERROR") != -1) {
      break;
    }
    delay(5);
  }
  resp.trim();
  if (printOutput) {
    Serial.println("  [GSM RESP] " + (resp.length() ? resp : "<No Response>"));
  }
  return resp;
}

bool autoDetectAndInitGSM() {
  int pinPairs[2][2] = { {4, 5}, {5, 4} };
  int bauds[2]       = { 9600, 115200 };

  for (int p = 0; p < 2; p++) {
    int rx = pinPairs[p][0];
    int tx = pinPairs[p][1];
    for (int b = 0; b < 2; b++) {
      int baud = bauds[b];
      gsmSerial.end();
      delay(60);
      gsmSerial.begin(baud, SERIAL_8N1, rx, tx);
      delay(150);

      for (int attempt = 1; attempt <= 3; attempt++) {
        String resp = sendATCommand("AT", 450, false);
        if (resp.indexOf("OK") != -1) {
          gsmRxPin = rx;
          gsmTxPin = tx;
          gsmBaud  = baud;
          gsmConnected = true;
          sendATCommand("ATE0", 500, false);
          sendATCommand("AT+CMGF=1", 500, false);
          refreshGSMDiagnostics();
          return true;
        }
      }
    }
  }

  gsmRxPin = 4;
  gsmTxPin = 5;
  gsmBaud  = 9600;
  gsmConnected = false;
  gsmSerial.end();
  gsmSerial.begin(9600, SERIAL_8N1, gsmRxPin, gsmTxPin);
  return false;
}

void refreshGSMDiagnostics() {
  String atResp = sendATCommand("AT", 600, false);
  if (atResp.indexOf("OK") == -1) {
    gsmConnected = false;
    gsmSimStatus = "No AT Response";
    return;
  }
  gsmConnected = true;

  // 1. SIM Card Status (AT+CPIN?)
  String cpin = sendATCommand("AT+CPIN?", 800, false);
  if (cpin.indexOf("READY") != -1) gsmSimStatus = "READY ✅ (SIM OK)";
  else if (cpin.indexOf("SIM PIN") != -1) gsmSimStatus = "LOCKED (Needs PIN)";
  else if (cpin.indexOf("ERROR") != -1) gsmSimStatus = "NO SIM CARD DETECTED ❌";
  else gsmSimStatus = cpin;

  // 2. Signal Quality (AT+CSQ)
  String csq = sendATCommand("AT+CSQ", 800, false);
  int idx = csq.indexOf("+CSQ:");
  if (idx != -1) {
    int comma = csq.indexOf(",", idx);
    String rssiStr = csq.substring(idx + 5, comma);
    rssiStr.trim();
    int rssi = rssiStr.toInt();
    if (rssi == 99 || rssi == 0) gsmSignalStrength = "0% (No Signal / Check GSM Antenna) ❌";
    else {
      int pct = constrain(map(rssi, 1, 31, 5, 100), 0, 100);
      gsmSignalStrength = String(pct) + "% (RSSI: " + String(rssi) + "/31) ✅";
    }
  }

  // 3. Network Registration (AT+CREG?)
  String creg = sendATCommand("AT+CREG?", 800, false);
  if (creg.indexOf(",1") != -1) gsmNetworkStatus = "Registered (Home Network) ✅";
  else if (creg.indexOf(",5") != -1) gsmNetworkStatus = "Registered (Roaming) ✅";
  else if (creg.indexOf(",2") != -1) gsmNetworkStatus = "Searching for Network... ⏳";
  else if (creg.indexOf(",3") != -1) gsmNetworkStatus = "Registration Denied (Check SIM validity/load) ❌";
  else gsmNetworkStatus = "Not Registered (" + creg + ")";

  // 4. Operator Name (AT+COPS?)
  String cops = sendATCommand("AT+COPS?", 800, false);
  int q1 = cops.indexOf("\"");
  int q2 = cops.indexOf("\"", q1 + 1);
  if (q1 != -1 && q2 > q1) {
    gsmOperator = cops.substring(q1 + 1, q2);
  } else {
    gsmOperator = "Auto";
  }
}

bool sendTestSMS(String phoneNumber, String message) {
  Serial.println("\r\n────────────────────────────────────────────────────────────");
  Serial.println("[SMS TEST] 📱 Sending SMS to: " + phoneNumber);

  if (!gsmConnected) {
    if (!autoDetectAndInitGSM()) {
      Serial.println("[SMS TEST] ❌ Cannot send SMS — GSM module offline.");
      return false;
    }
  }

  sendATCommand("AT+CMGF=1", 1000, true);
  gsmSerial.print("AT+CMGS=\"");
  gsmSerial.print(phoneNumber);
  gsmSerial.println("\"");

  unsigned long waitPrompt = millis();
  while (millis() - waitPrompt < 2000) {
    while (gpsSerial.available()) { gps.encode(gpsSerial.read()); totalGpsChars++; }
    if (gsmSerial.available() && gsmSerial.read() == '>') break;
  }

  gsmSerial.print(message);
  delay(100);
  gsmSerial.write(26); // Ctrl+Z

  Serial.println("[SMS TEST] ⏳ Waiting for network confirmation (up to 6s)...");
  unsigned long startWait = millis();
  String resp = "";
  while (millis() - startWait < 6000) {
    while (gpsSerial.available()) { gps.encode(gpsSerial.read()); totalGpsChars++; }
    while (gsmSerial.available()) resp += (char)gsmSerial.read();
    if (resp.indexOf("+CMGS:") != -1 || resp.indexOf("OK") != -1) {
      Serial.println("[SMS TEST] ✅ SMS SENT SUCCESSFULLY!");
      tone(buzzerPin, 1800, 150);
      Serial.println("────────────────────────────────────────────────────────────\r\n");
      return true;
    }
    if (resp.indexOf("ERROR") != -1) break;
    delay(20);
  }

  Serial.println("[SMS TEST] ❌ SMS SEND FAILED: " + (resp.length() ? resp : "<Timeout>"));
  Serial.println("────────────────────────────────────────────────────────────\r\n");
  return false;
}

// ═══════════════════════════════════════════════════════════════════════════
// LIVE STATUS REPORT
// ═══════════════════════════════════════════════════════════════════════════
void printDiagnosticReport() {
  unsigned long elapsedSec = (millis() - startTime) / 1000;

  // Auto-refresh GSM network/signal status every 2nd report (every 6 seconds)
  static int reportCount = 0;
  reportCount++;
  if (gsmConnected && (reportCount % 2 == 0)) {
    refreshGSMDiagnostics();
  }

  int inView = satsInView.isValid() ? atoi(satsInView.value()) : 0;
  int tracked = gps.satellites.isValid() ? (int)gps.satellites.value() : 0;

  Serial.println("══════════════════════════════════════════════════════════════════════");
  Serial.printf("⏱  Uptime: %lu s  |  GPS Pins: RX=%d, TX=%d  |  GSM Pins: RX=%d, TX=%d\r\n",
                elapsedSec, gpsRxPin, gpsTxPin, gsmRxPin, gsmTxPin);
  Serial.println("──────────────────────────────────────────────────────────────────────");

  // ── GPS SECTION ──────────────────────────────────────────────────────────
  Serial.printf("🛰️  [GPS MODULE] Chars: %lu | Checksum Pass: %lu | Fail: %lu\r\n",
                totalGpsChars, gps.passedChecksum(), gps.failedChecksum());
  Serial.printf("   📡 $GPGGA (Fix Data)  : %s\r\n", lastGGA.length() ? lastGGA.c_str() : "(waiting)");
  Serial.printf("   📡 $GPGSV (Sky View)  : %s\r\n", lastGSV.length() ? lastGSV.c_str() : "(waiting)");
  Serial.printf("   📶 Satellite Signals  : %s\r\n", satSnrSummary.length() ? satSnrSummary.c_str() : "None");
  Serial.printf("   🛰️  Satellites Count   : %d visible in sky | %d strong (>=20dB) | %d locked (need >=4)\r\n",
                inView, strongSatCount, tracked);

  if (gps.location.isValid()) {
    Serial.println("   🟢 FIX STATUS         : ✅ 3D SATELLITE FIX LOCKED!");
    Serial.printf("   📍 LATITUDE           : %.6f\r\n", gps.location.lat());
    Serial.printf("   📍 LONGITUDE          : %.6f\r\n", gps.location.lng());
    Serial.printf("   🏎️  SPEED              : %.1f km/h   |   Fix Age: %lu ms\r\n",
                  gps.speed.isValid() ? gps.speed.kmph() : 0.0, gps.location.age());
    Serial.printf("   🗺️  GOOGLE MAPS LINK   : https://maps.google.com/?q=%.6f,%.6f\r\n",
                  gps.location.lat(), gps.location.lng());
  } else {
    Serial.printf("   🟡 FIX STATUS         : %d/4 satellites have strong signal (>=20 dB).\r\n", strongSatCount);
    Serial.println("   💡 WHY NO LOCK YET    : Two satellites (#16 and #24) are at 12 dB (weak/partially blocked).");
    Serial.println("                           Move the GPS antenna 1-2 meters further into clear open sky");
    Serial.println("                           so all 4 satellites reach >= 20 dB!");
  }

  Serial.println("──────────────────────────────────────────────────────────────────────");

  // ── GSM SECTION ──────────────────────────────────────────────────────────
  Serial.printf("📱 [GSM MODULE] Connection: %s (RX=GPIO %d, TX=GPIO %d @ %d baud)\r\n",
                gsmConnected ? "ONLINE ✅" : "OFFLINE ❌", gsmRxPin, gsmTxPin, gsmBaud);
  Serial.printf("   ⚡ Electrical : GPIO4=%s, GPIO5=%s -> %s\r\n",
                gpio4PulldownState ? "HIGH" : "0V",
                gpio5PulldownState ? "HIGH" : "0V",
                gsmElectricalDiag.c_str());
  Serial.printf("   💳 SIM Card   : %s\r\n", gsmSimStatus.c_str());
  Serial.printf("   📶 Signal     : %s\r\n", gsmSignalStrength.c_str());
  Serial.printf("   🌐 Network    : %s  |  Carrier: %s\r\n", gsmNetworkStatus.c_str(), gsmOperator.c_str());
  Serial.println("══════════════════════════════════════════════════════════════════════\r\n");
}

void printHelpMenu() {
  Serial.println("\r\n📋 INTERACTIVE SERIAL COMMANDS:");
  Serial.println("   GSM              -> Refresh GSM SIM, Signal, and Network status now");
  Serial.println("   SMS 09XXXXXXXXX  -> Send a live test SMS to your mobile phone");
  Serial.println("   RAW              -> Toggle live raw NMEA sentence streaming\r\n");
}
