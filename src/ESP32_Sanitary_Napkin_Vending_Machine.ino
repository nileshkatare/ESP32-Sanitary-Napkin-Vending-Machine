#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <AccelStepper.h>

// ================= LCD =================
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ================= BUTTONS =================
#define BUTTON_A 32
#define BUTTON_B 33
#define BUTTON_C 27

// ================= BUZZER =================
#define BUZZER_PIN 2

// ================= COIN ACCEPTOR =================
#define COIN_PIN 23

// ================= MOTOR 1: XL =================
#define M1_IN1 13
#define M1_IN2 14
#define M1_IN3 16
#define M1_IN4 17

// ================= MOTOR 2: XXL =================
#define M2_IN1 18
#define M2_IN2 19
#define M2_IN3 25
#define M2_IN4 26

// ================= MOTOR 3: XL+ =================
#define M3_IN1 4
#define M3_IN2 5
#define M3_IN3 12
#define M3_IN4 15

// Motor sequence: IN1, IN3, IN2, IN4
AccelStepper motor1(AccelStepper::HALF4WIRE,
                    M1_IN1, M1_IN3, M1_IN2, M1_IN4);

AccelStepper motor2(AccelStepper::HALF4WIRE,
                    M2_IN1, M2_IN3, M2_IN2, M2_IN4);

AccelStepper motor3(AccelStepper::HALF4WIRE,
                    M3_IN1, M3_IN3, M3_IN2, M3_IN4);

// ================= PRODUCT PRICES =================
const int PRICE_XL  = 5;
const int PRICE_XXL = 15;
const int PRICE_XLP = 10;

// Approximately 1.25 output revolutions
const long DISPENSE_STEPS = 5120;

// ================= TIMING =================
const unsigned long PAYMENT_TIMEOUT = 60000UL;
const unsigned long COIN_GAP_MS = 250;
const unsigned long MESSAGE_TIME = 2500;

// ================= COIN PULSE VARIABLES =================
volatile unsigned int coinPulses = 0;
volatile unsigned long lastCoinPulseMs = 0;

unsigned int processedPulses = 0;

// ================= MACHINE STATE =================
enum MachineState {
  IDLE,
  WAITING_FOR_PAYMENT,
  DISPENSING,
  SHOW_MESSAGE
};

MachineState state = IDLE;

int balance = 0;
int selectedPrice = 0;
String selectedName = "";

unsigned long selectionStartMs = 0;
unsigned long messageStartMs = 0;

bool returnToIdleAfterMessage = false;

// ================= BUZZER =================
void beepBuzzer(unsigned int durationMs) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(durationMs);
  digitalWrite(BUZZER_PIN, LOW);
}

// ================= IDLE DISPLAY =================
// Balance zero: only Welcome!
// Balance above zero: show available balance.
void showIdleScreen() {
  lcd.clear();

  if (balance == 0) {
    lcd.setCursor(0, 0);
    lcd.print("Welcome!");
  } else {
    lcd.setCursor(0, 0);
    lcd.print("Available Balance");

    lcd.setCursor(0, 1);
    lcd.print("Rs: ");
    lcd.print(balance);
  }
}

// ================= PRODUCT DISPLAY =================
void showSelection() {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(selectedName);
  lcd.print(" Price Rs ");
  lcd.print(selectedPrice);

  lcd.setCursor(0, 1);

  int remaining = selectedPrice - balance;

  if (remaining > 0) {
    lcd.print("Need Rs ");
    lcd.print(remaining);
    lcd.print(" more");
  } else {
    lcd.print("Payment OK!");
  }
}

void showDispensing() {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Dispensing ");
  lcd.print(selectedName);

  lcd.setCursor(0, 1);
  lcd.print("Please wait...");
}

void showCancelled() {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Selection");
  lcd.setCursor(0, 1);
  lcd.print("Cancelled");
}

void showCoinAccepted(int coinValue) {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Coin: Rs ");
  lcd.print(coinValue);

  lcd.setCursor(0, 1);
  lcd.print("Balance: Rs ");
  lcd.print(balance);
}

// ================= COIN ACCEPTOR ISR =================
void IRAM_ATTR coinPulseISR() {
  coinPulses++;
  lastCoinPulseMs = millis();
}

// ================= COIN VALUE =================
// ASSUMED coin pulse mapping:
// 1 pulse  = Rs 1
// 2 pulses = Rs 2
// 5 pulses = Rs 5
// 10 pulses = Rs 10
// 20 pulses = Rs 20
//
// Change this function if your acceptor uses
// a different number of pulses per coin.
int getCoinValue(unsigned int pulses) {
  switch (pulses) {
    case 1:  return 1;
    case 2:  return 2;
    case 5:  return 5;
    case 10: return 10;
    case 20: return 20;
    default: return 0;
  }
}

// ================= START DISPENSING =================
void startDispensing() {
  state = DISPENSING;
  showDispensing();

  if (selectedName == "XL") {
    motor1.move(DISPENSE_STEPS);
  } else if (selectedName == "XXL") {
    motor2.move(DISPENSE_STEPS);
  } else if (selectedName == "XL+") {
    motor3.move(DISPENSE_STEPS);
  }
}

// ================= MOTOR STATUS =================
void runMotors() {
  motor1.run();
  motor2.run();
  motor3.run();
}

bool selectedMotorFinished() {
  if (selectedName == "XL") {
    return motor1.distanceToGo() == 0;
  }

  if (selectedName == "XXL") {
    return motor2.distanceToGo() == 0;
  }

  if (selectedName == "XL+") {
    return motor3.distanceToGo() == 0;
  }

  return true;
}

// ================= SELECT PRODUCT =================
void selectProduct(const String &name, int price) {
  if (state != IDLE && state != WAITING_FOR_PAYMENT) {
    return;
  }

  // Button press beep
  beepBuzzer(80);

  selectedName = name;
  selectedPrice = price;
  selectionStartMs = millis();
  state = WAITING_FOR_PAYMENT;

  showSelection();

  // Use existing balance if sufficient
  if (balance >= selectedPrice) {
    balance -= selectedPrice;
    startDispensing();
  }
}

// ================= BUTTON CHECK =================
void checkButtons() {
  static unsigned long lastButtonMs = 0;

  if (millis() - lastButtonMs < 250) {
    return;
  }

  if (digitalRead(BUTTON_A) == LOW) {
    lastButtonMs = millis();
    selectProduct("XL", PRICE_XL);
  } else if (digitalRead(BUTTON_B) == LOW) {
    lastButtonMs = millis();
    selectProduct("XXL", PRICE_XXL);
  } else if (digitalRead(BUTTON_C) == LOW) {
    lastButtonMs = millis();
    selectProduct("XL+", PRICE_XLP);
  }
}

// ================= PROCESS COINS =================
void checkCoinAcceptor() {
  unsigned int pulsesSnapshot;
  unsigned long lastPulseSnapshot;

  noInterrupts();
  pulsesSnapshot = coinPulses;
  lastPulseSnapshot = lastCoinPulseMs;
  interrupts();

  if (pulsesSnapshot == processedPulses) {
    return;
  }

  // Wait for all pulses for this coin to finish
  if (millis() - lastPulseSnapshot < COIN_GAP_MS) {
    return;
  }

  unsigned int newPulses = pulsesSnapshot - processedPulses;
  processedPulses = pulsesSnapshot;

  int coinValue = getCoinValue(newPulses);

  if (coinValue <= 0) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Invalid coin");
    lcd.setCursor(0, 1);
    lcd.print("Check coin setup");

    messageStartMs = millis();
    state = SHOW_MESSAGE;
    returnToIdleAfterMessage = true;
    return;
  }

  // Add the coin value to stored balance
  balance += coinValue;

  // Don't interrupt the motor display while dispensing
  if (state == DISPENSING) {
    return;
  }

  if (state == WAITING_FOR_PAYMENT) {
    showSelection();

    // Automatically dispense once payment is sufficient
    if (balance >= selectedPrice) {
      balance -= selectedPrice;
      startDispensing();
    }
  } else {
    showCoinAccepted(coinValue);

    messageStartMs = millis();
    state = SHOW_MESSAGE;
    returnToIdleAfterMessage = true;
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);

  lcd.begin();
  lcd.backlight();

  pinMode(BUTTON_A, INPUT_PULLUP);
  pinMode(BUTTON_B, INPUT_PULLUP);
  pinMode(BUTTON_C, INPUT_PULLUP);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  pinMode(COIN_PIN, INPUT_PULLUP);

  attachInterrupt(
    digitalPinToInterrupt(COIN_PIN),
    coinPulseISR,
    FALLING
  );

  motor1.setMaxSpeed(500);
  motor1.setAcceleration(250);

  motor2.setMaxSpeed(500);
  motor2.setAcceleration(250);

  motor3.setMaxSpeed(500);
  motor3.setAcceleration(250);

  showIdleScreen();
}

// ================= MAIN LOOP =================
void loop() {
  checkCoinAcceptor();

  // Keep stepper motors moving without long delays
  if (state == DISPENSING) {
    runMotors();

    if (selectedMotorFinished()) {
      // Beep after motor rotation is complete
      beepBuzzer(200);

      selectedName = "";
      selectedPrice = 0;

      state = IDLE;
      showIdleScreen();
    }

    return;
  }

  if (state == WAITING_FOR_PAYMENT) {
    checkButtons();

    if (state == WAITING_FOR_PAYMENT &&
        millis() - selectionStartMs >= PAYMENT_TIMEOUT) {

      // Keep the balance for the next purchase
      selectedName = "";
      selectedPrice = 0;

      showCancelled();
      messageStartMs = millis();
      state = SHOW_MESSAGE;
      returnToIdleAfterMessage = true;
    }

    return;
  }

  if (state == SHOW_MESSAGE) {
    if (millis() - messageStartMs >= MESSAGE_TIME) {
      state = IDLE;
      showIdleScreen();
    }

    return;
  }

  // IDLE
  checkButtons();
}