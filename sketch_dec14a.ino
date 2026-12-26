#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Encoder Pins
const int encoderA = 2;
const int encoderB = 3;

// Buttons
const int buttonP = 6;
const int buttonPI = 5;
const int buttonPID = 4;

// LEDs
const int redLED = 12;
const int greenLED = 8;
const int yellowLED = 7;

// Motor Driver
const int ENA = 11;
const int IN1 = 10;
const int IN2 = 9;

// Potentiometer
const int potPin = A0;

// Encoder Settings
volatile long encoderCount = 0;

const float PPR = 616.0;
const float maxRPM = 140.0;

// Controller Parameters
float Kp = 1.5;
float Ki = 2.0;
float Kd = 0.05;

// Variables
float targetRPM = 0;
float actualRPM = 0;

float error = 0;
float previousError = 0;
float integral = 0;
float derivative = 0;

int pwmValue = 0;

// Timing
unsigned long previousTime = 0;
unsigned long previousLCD = 0;

const unsigned long sampleTime = 100;

// Control Modes
enum Mode {
  OPEN_LOOP,
  P_MODE,
  PI_MODE,
  PID_MODE
};

Mode currentMode = OPEN_LOOP;

// Button Settings
const int buttonPins[3] = {
  buttonP, buttonPI, buttonPID
};

Mode buttonModes[3] = {
  P_MODE, PI_MODE, PID_MODE
};

int lastReading[3] = {HIGH, HIGH, HIGH};
int stableState[3] = {HIGH, HIGH, HIGH};

unsigned long lastDebounce[3] = {0, 0, 0};

const unsigned long debounceDelay = 50;


// Encoder Interrupt
void countEncoder() {
  encoderCount++;
}


// Get Mode Name
const char* getModeName() {

  switch (currentMode) {

    case OPEN_LOOP:
      return "OPEN";

    case P_MODE:
      return "P";

    case PI_MODE:
      return "PI";

    case PID_MODE:
      return "PID";
  }

  return "OPEN";
}


// LED Control
void updateLEDs() {

  digitalWrite(redLED, LOW);
  digitalWrite(greenLED, LOW);
  digitalWrite(yellowLED, LOW);

  switch (currentMode) {

    case OPEN_LOOP:
      digitalWrite(greenLED, HIGH);
      break;

    case P_MODE:
      digitalWrite(redLED, HIGH);
      break;

    case PI_MODE:
      digitalWrite(yellowLED, HIGH);
      break;

    case PID_MODE:
      digitalWrite(redLED, HIGH);
      digitalWrite(greenLED, HIGH);
      digitalWrite(yellowLED, HIGH);
      break;
  }
}


// Change Control Mode
void changeMode(Mode newMode) {

  if (currentMode == newMode) {
    currentMode = OPEN_LOOP;
  }
  else {
    currentMode = newMode;
  }

  integral = 0;
  previousError = targetRPM - actualRPM;

  updateLEDs();

  updateLCD();
}


// Read Buttons
void checkButtons() {

  for (int i = 0; i < 3; i++) {

    int reading = digitalRead(buttonPins[i]);

    if (reading != lastReading[i]) {
      lastDebounce[i] = millis();
    }

    if (millis() - lastDebounce[i] >= debounceDelay) {

      if (reading != stableState[i]) {

        stableState[i] = reading;

        if (stableState[i] == LOW) {
          changeMode(buttonModes[i]);
        }
      }
    }

    lastReading[i] = reading;
  }
}


// LCD Display
void updateLCD() {

  char line1[17];
  char line2[17];

  snprintf(
    line1,
    sizeof(line1),
    "%-4s Target:%3d",
    getModeName(),
    (int)targetRPM
  );

  snprintf(
    line2,
    sizeof(line2),
    "Actual:%3d RPM  ",
    (int)actualRPM
  );

  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.print(" ");

  lcd.setCursor(0, 1);
  lcd.print(line2);
}


// Setup
void setup() {

  Serial.begin(115200);

  pinMode(encoderA, INPUT_PULLUP);
  pinMode(encoderB, INPUT_PULLUP);

  attachInterrupt(
    digitalPinToInterrupt(encoderA),
    countEncoder,
    RISING
  );

  pinMode(buttonP, INPUT_PULLUP);
  pinMode(buttonPI, INPUT_PULLUP);
  pinMode(buttonPID, INPUT_PULLUP);

  pinMode(redLED, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(yellowLED, OUTPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(potPin, INPUT);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  analogWrite(ENA, 0);

  Wire.begin();

  lcd.init();
  lcd.backlight();
  lcd.clear();

  updateLEDs();
  updateLCD();

  previousTime = millis();
}


// Main Loop
void loop() {

  checkButtons();

  unsigned long currentTime = millis();

  // Read Potentiometer
  int potValue = analogRead(potPin);

  targetRPM = (potValue / 1023.0) * maxRPM;


  // Calculate Speed
  if (currentTime - previousTime >= sampleTime) {

    float dt = (currentTime - previousTime) / 1000.0;

    previousTime = currentTime;

    noInterrupts();

    long pulses = encoderCount;
    encoderCount = 0;

    interrupts();

    actualRPM = (pulses * 60.0) / (PPR * dt);

    error = targetRPM - actualRPM;

    float output = 0;


    // Open Loop
    if (currentMode == OPEN_LOOP) {

      output = map(potValue, 0, 1023, 0, 255);

      integral = 0;
    }


    // P Controller
    else if (currentMode == P_MODE) {

      output = Kp * error;
    }


    // PI Controller
    else if (currentMode == PI_MODE) {

      integral += error * dt;

      integral = constrain(
        integral,
        -255.0 / Ki,
        255.0 / Ki
      );

      output = Kp * error + Ki * integral;
    }


    // PID Controller
    else if (currentMode == PID_MODE) {

      integral += error * dt;

      integral = constrain(
        integral,
        -255.0 / Ki,
        255.0 / Ki
      );

      derivative = (error - previousError) / dt;

      output = Kp * error
             + Ki * integral
             + Kd * derivative;
    }


    // Stop Motor at Zero Reference
    if (targetRPM < 1.0) {

      output = 0;
      integral = 0;
    }


    // PWM Output
    pwmValue = (int)constrain(
      output,
      0.0,
      255.0
    );

    analogWrite(ENA, pwmValue);

    previousError = error;


    // Serial Plotter
    Serial.print("Target_RPM:");
    Serial.print(targetRPM);

    Serial.print("\tActual_RPM:");
    Serial.print(actualRPM);

    Serial.print("\tPWM:");
    Serial.println(pwmValue);
  }


  // Update LCD
  if (currentTime - previousLCD >= 1000) {

    previousLCD = currentTime;

    updateLCD();
  }
}