#include <DHT.h>

// -------- DHT --------
#define DHTPIN 2
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// -------- Ultrasonic --------
#define TRIG_PIN 9
#define ECHO_PIN 10

// -------- LEDs & Buzzer --------
#define RUN_LED 3
#define RISK_LED 4
#define BUZZER 5

float humidityHistory[5] = {0};
float movementHistory[5] = {0};
int indexPos = 0;

int highRiskDuration = 0;
float prevDistance = 0;

// -------- Ultrasonic Distance --------
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return prevDistance;

  return duration * 0.034 / 2;
}

// -------- Average Function --------
float average(float arr[]) {
  float sum = 0;
  for (int i = 0; i < 5; i++) {
    sum += arr[i];
  }
  return sum / 5.0;
}

// -------- Setup --------
void setup() {
  Serial.begin(9600);
  delay(2000);

  Serial.println("Indoor Risk Prediction (Simulated Pressure)");
  Serial.println("-------------------------------------------");

  dht.begin();
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(RUN_LED, OUTPUT);
  pinMode(RISK_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  randomSeed(analogRead(A0));
}

// -------- LOOP --------
void loop() {

  int riskScore = 0;

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT22 Read Failed!");
    delay(2000);
    return;
  }

  float pressure = random(9950, 10031) / 10.0;

  float distance = getDistance();
  float movement = abs(distance - prevDistance);
  prevDistance = distance;

  humidityHistory[indexPos] = humidity;
  movementHistory[indexPos] = movement;
  indexPos = (indexPos + 1) % 5;

  float avgHumidity = average(humidityHistory);
  float avgMovement = average(movementHistory);

  // -------- RISK LOGIC --------
  if (avgHumidity < 42) riskScore += 3;
  if (temperature >= 20 && temperature <= 30) riskScore += 2;
  if (avgMovement > 12) riskScore += 3;
  if (pressure < 1000) riskScore += 2;

  String riskLevel;

  if (riskScore <= 3) {
    riskLevel = "LOW";
    highRiskDuration = 0;
  }
  else if (riskScore <= 7) {
    riskLevel = "MEDIUM";
    highRiskDuration = 0;
  }
  else {
    riskLevel = "HIGH";
    highRiskDuration++;
  }

  // -------- CONFIDENCE --------
  int confidence = 50;
  if (riskLevel == "MEDIUM") confidence = 70;
  if (riskLevel == "HIGH") confidence = 85;

  // -------- LED & BUZZER CONTROL --------
  if (riskLevel == "LOW") {

    digitalWrite(RUN_LED, HIGH);
    digitalWrite(RISK_LED, LOW);
    noTone(BUZZER);
  }

  else if (riskLevel == "MEDIUM") {

    digitalWrite(RUN_LED, HIGH);
    digitalWrite(RISK_LED, HIGH);
    noTone(BUZZER);
  }

  else {  // HIGH

    digitalWrite(RUN_LED, HIGH);
    digitalWrite(RISK_LED, HIGH);

    if (highRiskDuration >= 3) {
      tone(BUZZER, 2000);
    }
  }

  // -------- SAME OUTPUT FORMAT --------
  Serial.println("====== Indoor Risk Analysis ======");

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");

  Serial.print("Avg Humidity: ");
  Serial.print(avgHumidity);
  Serial.println(" %");

  Serial.print("Simulated Pressure: ");
  Serial.print(pressure);
  Serial.println(" hPa");

  Serial.print("Avg Movement: ");
  Serial.println(avgMovement);

  Serial.print("Risk Level: ");
  Serial.print(riskLevel);
  Serial.print(" | Confidence: ");
  Serial.print(confidence);
  Serial.println("%");

  if (riskLevel == "HIGH" && highRiskDuration >= 3) {
    Serial.println("⚠ Sustained HIGH Risk - Action Recommended!");
  }

  Serial.println("=================================\n");

  delay(3000);
}