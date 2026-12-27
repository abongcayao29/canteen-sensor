
#define ENABLE_USER_AUTH
#define ENABLE_DATABASE

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <FirebaseClient.h>

// =====================================
// 1. CONNECTION SETTINGS
// =====================================

#define WIFI_SSID "-,^"
#define WIFI_PASSWORD "0987654321"

#define API_KEY "AIzaSyDgZfzJJLNHb5GhgyJ-poutkMw9ej1ExnQ"
#define USER_EMAIL "canteen-esp32@gmail.com"
#define USER_PASSWORD "sheenacybelbahogbilat"

#define DATABASE_URL "https://canteen-sensor-default-rtdb.asia-southeast1.firebasedatabase.app"

// =====================================
// 2. EXISTING HARDWARE PINS
// =====================================

const int IR_PINS[3] = {25, 26, 27};
const int SWITCH_PINS[2] = {32, 33};

const int GREEN_LEDS[3] = {16, 18, 21};
const int RED_LEDS[3] = {17, 19, 22};

// LOW means object detected, based on your working test.
const bool IR_ACTIVE_LOW = true;

// =====================================
// 3. FIREBASE OBJECTS
// =====================================

WiFiClientSecure ssl_client;

using AsyncClient = AsyncClientClass;
AsyncClient aClient(ssl_client);

UserAuth user_auth(API_KEY, USER_EMAIL, USER_PASSWORD);

FirebaseApp app;
RealtimeDatabase Database;

// Last values sent to Firebase
String lastTable[3] = {"", "", ""};
String lastStall[2] = {"", ""};

// =====================================
// STALL BUTTON TOGGLE SETTINGS
// =====================================

const unsigned long DEBOUNCE_DELAY = 50;

bool lastRawButton[2] = {HIGH, HIGH};
bool stableButton[2] = {HIGH, HIGH};

unsigned long lastDebounceTime[2] = {0, 0};

bool stallOpen[2] = {false, false};
void processData(AsyncResult &aResult);

// =====================================
// 4. SEND STATUS TO FIREBASE
// =====================================

void sendStatus(
  const char* path,
  const String& value,
  String& lastSent,
  const char* taskName
) {
  if (value == lastSent) return;

  lastSent = value;

  Database.set<String>(
    aClient,
    path,
    value,
    processData,
    taskName
  );

  Serial.print("Sending ");
  Serial.print(path);
  Serial.print(" = ");
  Serial.println(value);
}

// =====================================
// 5. FIREBASE RESPONSE
// =====================================

void processData(AsyncResult &aResult) {
  if (!aResult.isResult()) return;

  if (aResult.isEvent()) {
    Serial.printf(
      "Firebase event: %s\n",
      aResult.eventLog().message().c_str()
    );
  }

  if (aResult.isDebug()) {
    Serial.printf(
      "Firebase debug: %s\n",
      aResult.debug().c_str()
    );
  }

  if (aResult.isError()) {
    String task = aResult.uid().c_str();

    Serial.printf(
      "Firebase error: %s | Code: %d\n",
      aResult.error().message().c_str(),
      aResult.error().code()
    );

    // Allow failed values to be sent again.
    if (task == "table1") lastTable[0] = "";
    if (task == "table2") lastTable[1] = "";
    if (task == "table3") lastTable[2] = "";
    if (task == "stall1") lastStall[0] = "";
    if (task == "stall2") lastStall[1] = "";
  }

  if (aResult.available()) {
    Serial.printf(
      "Firebase response: %s\n",
      aResult.c_str()
    );
  }
}

// =====================================
// 6. SETUP
// =====================================

void setup() {
  Serial.begin(115200);

  // Configure sensors and LEDs
  for (int i = 0; i < 3; i++) {
    pinMode(IR_PINS[i], INPUT);
    pinMode(GREEN_LEDS[i], OUTPUT);
    pinMode(RED_LEDS[i], OUTPUT);

    digitalWrite(GREEN_LEDS[i], LOW);
    digitalWrite(RED_LEDS[i], LOW);
  }

  // Existing two-terminal switch wiring
  // Configure 4-pin tactile buttons
  for (int i = 0; i < 2; i++) {
    pinMode(SWITCH_PINS[i], INPUT_PULLUP);

  bool initialReading = digitalRead(SWITCH_PINS[i]);

  lastRawButton[i] = initialReading;
  stableButton[i] = initialReading;
}

  // Connect to phone hotspot
  
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  Serial.println("\nScanning nearby Wi-Fi networks...");

  int networks = WiFi.scanNetworks();

  Serial.printf("Networks found: %d\n", networks);

  for (int i = 0; i < networks; i++) {
    Serial.printf("%d. %s | Signal: %d dBm | Channel: %d\n",
      i + 1,
      WiFi.SSID(i).c_str(),
      WiFi.RSSI(i),
      WiFi.channel(i)
    );
  }

  WiFi.scanDelete();

  Serial.print("Target Wi-Fi: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to hotspot");

  unsigned long wifiStart = millis();

  while (WiFi.status() != WL_CONNECTED &&
        millis() - wifiStart < 20000) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Wi-Fi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.print("Wi-Fi failed. Status code: ");
    Serial.println((int)WiFi.status());

    if (WiFi.status() == WL_NO_SSID_AVAIL) {
      Serial.println("Cannot find the Wi-Fi network.");
    } else if (WiFi.status() == WL_CONNECT_FAILED) {
      Serial.println("Wi-Fi connection/authentication failed.");
    } else {
      Serial.println("Connection did not complete.");
    }
  }


  // Prototype TLS setting.
  // Certificate verification will need to be configured
  // for a hardened production deployment.
  ssl_client.setInsecure();

  // Initialize Firebase authentication
  initializeApp(
    aClient,
    app,
    getAuth(user_auth),
    processData,
    "authTask"
  );

  // Connect Firebase Realtime Database
  app.getApp<RealtimeDatabase>(Database);
  Database.url(DATABASE_URL);

  Serial.println("Firebase initialization started.");
}

// =====================================
// 7. MAIN LOOP
// =====================================

void loop() {
  app.loop();

  // Reconnect to hotspot if disconnected
  static unsigned long lastReconnect = 0;

  if (WiFi.status() != WL_CONNECTED &&
      millis() - lastReconnect >= 10000) {

    Serial.println("Reconnecting to hotspot...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    lastReconnect = millis();
  }

  // Detect Wi-Fi reconnection and resend all statuses
  static bool wasConnected = false;
  bool connected = (WiFi.status() == WL_CONNECTED);

  if (connected && !wasConnected) {
    lastTable[0] = "";
    lastTable[1] = "";
    lastTable[2] = "";
    lastStall[0] = "";
    lastStall[1] = "";
  }

  wasConnected = connected;

  bool detected[3];
  String tableStatus[3];

  // Read IR sensors and control LEDs
  for (int i = 0; i < 3; i++) {
    int raw = digitalRead(IR_PINS[i]);

    detected[i] = IR_ACTIVE_LOW
                    ? (raw == LOW)
                    : (raw == HIGH);

    // Occupied = red; Available = green
    digitalWrite(RED_LEDS[i],
                 detected[i] ? HIGH : LOW);

    digitalWrite(GREEN_LEDS[i],
                 detected[i] ? LOW : HIGH);

    tableStatus[i] = detected[i]
                       ? "occupied"
                       : "available";
  }

  // Read stall switches.
  // =====================================
  // READ STALL BUTTONS - TOGGLE MODE
  // =====================================

  for (int i = 0; i < 2; i++) {

    bool reading = digitalRead(SWITCH_PINS[i]);

    // Detect button signal changes
    if (reading != lastRawButton[i]) {
      lastDebounceTime[i] = millis();
      lastRawButton[i] = reading;
    }

    // Wait until the button signal stabilizes
    if (millis() - lastDebounceTime[i] >= DEBOUNCE_DELAY) {

      if (reading != stableButton[i]) {

        stableButton[i] = reading;

        // Toggle only when button is pressed
        if (stableButton[i] == LOW) {

          stallOpen[i] = !stallOpen[i];

          Serial.print("Stall ");
          Serial.print(i + 1);
          Serial.print(" is now: ");

          Serial.println(
            stallOpen[i] ? "OPEN" : "CLOSED"
          );
        }
      }
    }
  }

// Prepare Firebase status
String stallStatus[2];

stallStatus[0] = stallOpen[0] ? "open" : "closed";
stallStatus[1] = stallOpen[1] ? "open" : "closed";

  // Send status only when changed and Firebase is ready
  if (connected && app.ready()) {

    sendStatus(
      "/tables/table1/status",
      tableStatus[0],
      lastTable[0],
      "table1"
    );

    sendStatus(
      "/tables/table2/status",
      tableStatus[1],
      lastTable[1],
      "table2"
    );

    sendStatus(
      "/tables/table3/status",
      tableStatus[2],
      lastTable[2],
      "table3"
    );

    sendStatus(
      "/stalls/stall1/status",
      stallStatus[0],
      lastStall[0],
      "stall1"
    );

    sendStatus(
      "/stalls/stall2/status",
      stallStatus[1],
      lastStall[1],
      "stall2"
    );
  }

  delay(50);
}
