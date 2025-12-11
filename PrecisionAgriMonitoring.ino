#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN"
#define BLYNK_PRINT Serial

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <ModbusMaster.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <SoftwareSerial.h>

// WiFi Credentials
char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

// RS485 Modbus Setup (Soil NPK Sensor)
#define MAX485_DE D5
#define MAX485_RE_NEG D5
#define RX_PIN D7
#define TX_PIN D6
SoftwareSerial rs485Serial(RX_PIN, TX_PIN);
ModbusMaster node;

// DS18B20 Temperature Sensor (1-Wire)
#define ONE_WIRE_BUS D4
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Soil Moisture Sensor (Analog)
#define SOIL_MOISTURE_PIN A0

// RS485 Transmission Functions
void preTransmission() {
  digitalWrite(MAX485_RE_NEG, HIGH);
  digitalWrite(MAX485_DE, HIGH);
}

void postTransmission() {
  digitalWrite(MAX485_RE_NEG, LOW);
  digitalWrite(MAX485_DE, LOW);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n🚀 Starting Precision Agriculture System...");

  // Initialize Sensors and RS485
  pinMode(MAX485_RE_NEG, OUTPUT);
  pinMode(MAX485_DE, OUTPUT);
  digitalWrite(MAX485_RE_NEG, LOW);
  digitalWrite(MAX485_DE, LOW);
  rs485Serial.begin(9600);
  node.begin(1, rs485Serial);
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);
  
  sensors.begin();

  // Connect to WiFi
  Serial.print("🌐 Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, pass);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected!");
  } else {
    Serial.println("\n❌ WiFi Connection FAILED! Running Offline Mode.");
  }

  // Connect to Blynk (Non-blocking)
  Serial.println("🔄 Connecting to Blynk...");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  if (!Blynk.connected()) {
    Serial.println("⚠️ Blynk connection failed. Running offline.");
  } else {
    Serial.println("✅ Blynk Connected!");
  }

  Serial.println("✅ Setup Complete!");
}

void loop() {
  // Check Blynk Connection (If WiFi is OK)
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
  }

  // 🌡 Read Temperature Sensor
  sensors.requestTemperatures();
  float temperature = sensors.getTempCByIndex(0);
  Serial.print("🌡 Temperature: ");
  Serial.print(temperature);
  Serial.println("°C");
  if (Blynk.connected()) {
    Blynk.virtualWrite(V1, temperature);
  }

  // 💧 Read Soil Moisture Sensor
  int soilMoistureValue = analogRead(SOIL_MOISTURE_PIN);
  int moisturePercentage = map(soilMoistureValue, 1023, 300, 0, 100);
  Serial.print("💧 Soil Moisture: ");
  Serial.print(moisturePercentage);
  Serial.println("%");
  if (Blynk.connected()) {
    Blynk.virtualWrite(V2, moisturePercentage);
  }

  // 🟢 Read Soil NPK Values via RS485 Modbus
  Serial.print("Sending Modbus Request...");
uint8_t result = node.readHoldingRegisters(0x0000, 3);
Serial.print("Response: 0x");
Serial.println(result, HEX);


if (result == node.ku8MBSuccess) {
    Serial.println("✅ Modbus Read Success!");

    int nitrogen = node.getResponseBuffer(0);
    int phosphorus = node.getResponseBuffer(1);
    int potassium = node.getResponseBuffer(2);

    Serial.print("🟢 N: "); Serial.print(nitrogen);
    Serial.print(" 🟡 P: "); Serial.print(phosphorus);
    Serial.print(" 🔴 K: "); Serial.println(potassium);

    if (Blynk.connected()) {
      Blynk.virtualWrite(V3, nitrogen);
      Blynk.virtualWrite(V4, phosphorus);
      Blynk.virtualWrite(V5, potassium);
    }
} else {
    Serial.println("❌ Modbus Read Failed!");
    Serial.print("⚠️ Error reading Soil NPK! Error Code: 0x");
    Serial.println(result, HEX);
}

// Add a small delay before the next read
delay(2000); // Update every 2 seconds
}

