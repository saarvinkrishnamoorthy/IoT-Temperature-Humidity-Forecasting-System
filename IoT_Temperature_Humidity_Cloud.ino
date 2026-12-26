
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <ArduinoJson.h>

// DHT11 sensor configuration
#define DHTPIN 13
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// Wi-Fi configuration
const char* ssid = "REDMI Note 15 Pro+ 5G";
const char* password = "12345678900";

// Google Apps Script configuration
const char* serverURL = "https://script.google.com/macros/s/AKfycbw-sSCauKAtie3rU_8qFG13vE1dBc6jili5UfknCzk4iyNr2z1aC-GieeuDBWtiT8PW/exec";
const char* deviceToken = "Abcde09876@";

// Data collection interval
const unsigned long interval = 60000;

unsigned long previousMillis = 0;
bool firstReading = true;

// Connect to Wi-Fi
void connectWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi connection failed!");
  }
}

// Send sensor data to Google Sheets
void sendToGoogleSheets(float temperature,
                        float humidity) {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected!");
    return;
  }

  WiFiClientSecure client;

  // Prototype testing only
  client.setInsecure();

  HTTPClient http;

  if (!http.begin(client, serverURL)) {
    Serial.println("HTTP connection failed!");
    return;
  }

  http.setTimeout(15000);

  http.setFollowRedirects(
    HTTPC_DISABLE_FOLLOW_REDIRECTS
  );

  http.addHeader(
    "Content-Type", "application/json"
  );

  JsonDocument doc;

  doc["token"] = deviceToken;
  doc["temperature"] = temperature;
  doc["humidity"] = humidity;

  String jsonData;
  serializeJson(doc, jsonData);

  Serial.println("Sending data to Google Sheets...");

  int httpCode = http.POST(jsonData);
  String response = http.getString();

  // Handle Google Apps Script redirect
  if (httpCode == 302 || httpCode == 303) {

    String redirectURL = http.getLocation();

    http.end();

    if (redirectURL.startsWith(
        "https://script.googleusercontent.com/")) {

      if (http.begin(client, redirectURL)) {
        httpCode = http.GET();
        response = http.getString();
      }
    }
  }

  Serial.print("HTTP Code: ");
  Serial.println(httpCode);

  Serial.print("Server Response: ");
  Serial.println(response);

  JsonDocument result;

  DeserializationError error =
    deserializeJson(result, response);

  if (httpCode == 200 &&
      !error &&
      result["status"] == "success" &&
      result["saved"].as<int>() == 1) {

    Serial.println("Data saved successfully!");

  } else {
    Serial.println("Failed to confirm data submission!");
  }

  http.end();
}

void setup() {

  Serial.begin(115200);

  dht.begin();

  delay(2000);

  Serial.println("================================");
  Serial.println("IoT Temperature Humidity System");
  Serial.println("================================");

  WiFi.setAutoReconnect(true);

  connectWiFi();
}

void loop() {

  unsigned long currentMillis = millis();

  if (firstReading ||
      currentMillis - previousMillis >= interval) {

    firstReading = false;
    previousMillis = currentMillis;

    if (WiFi.status() != WL_CONNECTED) {
      connectWiFi();
    }

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    if (isnan(temperature) || isnan(humidity)) {

      Serial.println("Failed to read DHT sensor!");

    } else {

      Serial.println("--------------------------------");

      Serial.print("Temperature: ");
      Serial.print(temperature);
      Serial.println(" C");

      Serial.print("Humidity: ");
      Serial.print(humidity);
      Serial.println(" %");

      sendToGoogleSheets(temperature, humidity);

      Serial.println("--------------------------------");
    }
  }

  delay(100);
}
