#include <DHT.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// Pins
#define DHTPIN   2
#define DHTTYPE  DHT22

const int PIR_PIN        = 3;
const int SERVO_HEAT_PIN = 5;
const int SERVO_FAN_PIN  = 6;
const int BUTTON_PIN     = 7;
const int LIGHT_PIN      = 10;

// Objects
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 20, 4);   // 20x4 LCD
Servo servoHeat;
Servo servoFan;

// States
bool autoMode = true;   // AUTO / MANUAL
bool heaterOn = false;
bool fanOn    = false;

float lastTemp = 0;
float lastHum  = 0;

// Button debounce
int lastButtonRead = LOW;
int stableButtonState = LOW;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// DHT read interval
unsigned long lastSensorRead = 0;
const unsigned long sensorInterval = 2000;

void setup() {
  Serial.begin(9600);
  dht.begin();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("Smart lighting &");
  lcd.setCursor(0, 1); lcd.print("climate control");
  delay(1500);
  lcd.clear();

  pinMode(PIR_PIN,    INPUT);
  pinMode(LIGHT_PIN,  OUTPUT);
  pinMode(BUTTON_PIN, INPUT);

  servoHeat.attach(SERVO_HEAT_PIN);
  servoFan.attach(SERVO_FAN_PIN);

  servoHeat.write(90);
  servoFan.write(90);
}

// Button handler
void handleButton() {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonRead) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != stableButtonState) {
      stableButtonState = reading;
      if (stableButtonState == HIGH) {
        autoMode = !autoMode; // toggle mode
      }
    }
  }

  lastButtonRead = reading;
}

// Read DHT22
void readSensors() {
  if (millis() - lastSensorRead < sensorInterval) return;
  lastSensorRead = millis();

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (!isnan(h) && !isnan(t)) {
    lastHum  = h;
    lastTemp = t;
  } else {
    Serial.println("DHT read error");
  }
}

// Climate control logic
void controlClimate() {
  if (!autoMode) {
    heaterOn = false;
    fanOn = false;
    servoHeat.write(90);
    servoFan.write(90);
    return;
  }

  if (lastTemp < 22.0) {           // cold → heater ON
    heaterOn = true;
    fanOn = false;
    servoHeat.write(120);
    servoFan.write(0);
  } else if (lastTemp > 26.0) {    // hot → fan ON
    heaterOn = false;
    fanOn = true;
    servoHeat.write(0);
    servoFan.write(120);
  } else {                         // comfortable
    heaterOn = false;
    fanOn = false;
    servoHeat.write(90);
    servoFan.write(90);
  }
}

// LCD update
void updateLcd(bool motion) {
  lcd.setCursor(0, 0);
  lcd.print("T:"); lcd.print(lastTemp, 1); lcd.print((char)223); lcd.print("C ");
  lcd.print("H:"); lcd.print(lastHum, 0); lcd.print("% ");

  lcd.setCursor(0, 1);
  lcd.print("Mode: ");
  lcd.print(autoMode ? "AUTO   " : "MANUAL ");

  lcd.setCursor(0, 2);
  lcd.print("Heat:"); lcd.print(heaterOn ? "ON " : "OFF");
  lcd.print("  Fan:"); lcd.print(fanOn ? "ON " : "OFF");

  lcd.setCursor(0, 3);
  lcd.print("Light:"); lcd.print(motion ? "ON " : "OFF");
  lcd.print(" PIR ");
}

void loop() {
  handleButton();
  readSensors();

  bool motion = digitalRead(PIR_PIN);
  digitalWrite(LIGHT_PIN, motion ? HIGH : LOW);

  controlClimate();
  updateLcd(motion);

  Serial.print("T="); Serial.print(lastTemp);
  Serial.print("C  H="); Serial.print(lastHum);
  Serial.print("%  Mode="); Serial.print(autoMode ? "AUTO" : "MANUAL");
  Serial.print("  Motion="); Serial.println(motion);

  delay(200);
}
