//1234 (OTA password)
#include <WiFi.h>
#include <ArduinoOTA.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>

// Wi-Fi credentials
#define WIFI_SSID "LOFDXB"
#define WIFI_PASSWORD "Labaccess@123"

// Firebase configuration
#define API_KEY "AIzaSyBwcPJTcWvgDkx4p909YSoF1Q1k4biaVmI"
#define DATABASE_URL "https://esp32-led-828bb-default-rtdb.firebaseio.com"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

const int LED_PINS[] = {4, 33, 26, 25, 13};
const int NUM_LEDS = 5;
int brightnessLevels[6] = {0, 30, 80, 120, 160, 200};
int lastBrightness = 0;  // <-- Track the last brightness

// Smooth transition function
void smoothTransition(int from, int to) {
  if (from == to) return;
  int step = (from < to) ? 1 : -1;
  for (int b = from; b != to; b += step) {
    for (int i = 0; i < NUM_LEDS; i++) {
      analogWrite(LED_PINS[i], b);
    }
    delay(5); // Adjust for speed of transition
  }
  // Ensure final value is set
  for (int i = 0; i < NUM_LEDS; i++) {
    analogWrite(LED_PINS[i], to);
  }
}

void setup() {
  Serial.begin(115200);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to Wi-Fi");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  // Use anonymous sign-in
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Anonymous authentication succeeded");
  } else {
    Serial.printf("Anonymous authentication failed: %s\n", config.signer.signupError.message.c_str());
  }
  ArduinoOTA.setHostname("ESP32_LED"); // Name that appears in Arduino IDE

  ArduinoOTA.onStart([]() {
    Serial.println("Start updating...");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nEnd");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR) Serial.println("End Failed");
  });

  ArduinoOTA.begin();
  Serial.println("OTA Ready");

  for (int i = 0; i < NUM_LEDS; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    analogWrite(LED_PINS[i], 0);
  }

}

void loop() {
  ArduinoOTA.handle();
  if (Firebase.ready() && Firebase.RTDB.getString(&fbdo, "/ledCommand")) {
    String command = fbdo.stringData();
    Serial.println("Command received: " + command);

    int brightness = 0;

    if (command == "OFF") {
      brightness = 0;
    } else if (command.startsWith("B")) {
      int level = command.substring(1).toInt();
      if (level >= 1 && level <= 5) {
        brightness = brightnessLevels[level];
      }
    }

    // Smooth transition from lastBrightness to new brightness
    smoothTransition(lastBrightness, brightness);
    lastBrightness = brightness;

    Serial.println("Brightness set to: " + String(brightness));

  } else {
    Serial.println("Failed to read from Firebase: " + fbdo.errorReason());
  }

  delay(1000);
}

