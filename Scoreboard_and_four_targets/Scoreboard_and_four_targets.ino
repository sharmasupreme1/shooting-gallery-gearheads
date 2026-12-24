/*
Gearheads Semester Project
Scoreboard Setup with 4 targets

TJ Gonzalez
ME2230 Mechanical Design Analysis
03 April 2026
*/

#include <Servo.h>
#include <LiquidCrystal.h>

#define NUM_TARGETS 4

// ----------- Pins -----------
const int startButtonPin = 7;
const int hitButtonPins[NUM_TARGETS] = {6, 3, 2, A1};
const int servoPins[NUM_TARGETS]     = {5, 4, A2, A3};
const int buzzerPin = A4;

// LCD: RS, EN, D4, D5, D6, D7
LiquidCrystal lcd(8, 9, 10, 11, 12, 13);

// ----------- Servos -----------
Servo servos[NUM_TARGETS];

// ----------- Game Variables -----------
bool gameRunning = false;
unsigned long gameStartTime = 0;
const unsigned long gameDuration = 30000;
int score = 0;

// ----------- Target Timing -----------
bool targetDown[NUM_TARGETS];
unsigned long targetDownTime[NUM_TARGETS];
unsigned long targetDelay[NUM_TARGETS];

// ----------- Debounce Settings -----------
const unsigned long debounceDelay = 50;

// Start button debounce
bool startButtonState = LOW;
bool lastStartButtonState = LOW;
unsigned long lastStartDebounceTime = 0;

// Hit button debounce
bool hitButtonState[NUM_TARGETS];
bool lastHitButtonState[NUM_TARGETS];
unsigned long lastHitDebounceTime[NUM_TARGETS];

// -------------------------------------
void setup() {
  pinMode(startButtonPin, INPUT);
  pinMode(buzzerPin, OUTPUT);

  for (int i = 0; i < NUM_TARGETS; i++) {
    pinMode(hitButtonPins[i], INPUT);

    servos[i].attach(servoPins[i]);
    servos[i].write(180);   // targets start down
    delay(100);
    servos[i].detach();    // prevent startup buzz

    targetDown[i] = false;
    hitButtonState[i] = LOW;
    lastHitButtonState[i] = LOW;
  }

  lcd.begin(16, 2);
  lcd.print("Target Ready");
  lcd.setCursor(0, 1);
  lcd.print("Press START");

  randomSeed(analogRead(A0));
}

// -------------------------------------
void loop() {

  unsigned long now = millis();

  // ----------- START BUTTON (DEBOUNCED) -----------
  bool startReading = digitalRead(startButtonPin);

  if (startReading != lastStartButtonState) {
    lastStartDebounceTime = now;
  }

  if ((now - lastStartDebounceTime) > debounceDelay) {
    if (startReading == HIGH && startButtonState == LOW && !gameRunning) {
      gameRunning = true;
      gameStartTime = now;
      score = 0;

      for (int i = 0; i < NUM_TARGETS; i++) {
        servos[i].attach(servoPins[i]);
        servos[i].write(90);   // raise targets
        delay(150);            // settle
        servos[i].detach();

        targetDown[i] = false;
      }

      lcd.clear();
      lcd.print("Time: 30");
      lcd.setCursor(0, 1);
      lcd.print("Score: 0");
    }
    startButtonState = startReading;
  }
  lastStartButtonState = startReading;

  if (!gameRunning) return;

  // ----------- GAME TIMER -----------
  unsigned long elapsed = now - gameStartTime;
  int timeLeft = (gameDuration - elapsed) / 1000;

  lcd.setCursor(6, 0);
  lcd.print(timeLeft >= 0 ? timeLeft : 0);
  lcd.print("  ");

  lcd.setCursor(7, 1);
  lcd.print(score);
  lcd.print("   ");

  // ----------- TARGET LOGIC -----------
  for (int i = 0; i < NUM_TARGETS; i++) {

    bool hitReading = digitalRead(hitButtonPins[i]);

    if (hitReading != lastHitButtonState[i]) {
      lastHitDebounceTime[i] = now;
    }

    if ((now - lastHitDebounceTime[i]) > debounceDelay) {
      if (hitReading == HIGH && hitButtonState[i] == LOW && !targetDown[i]) {

        // Knock target down
        servos[i].attach(servoPins[i]);
        servos[i].write(180);

        score++;
        targetDown[i] = true;
        targetDownTime[i] = now;
        targetDelay[i] = random(1000, 7001);
      }
      hitButtonState[i] = hitReading;
    }

    lastHitButtonState[i] = hitReading;

    // ----------- Return target (detach after move) -----------
    if (targetDown[i] && (now - targetDownTime[i] >= targetDelay[i])) {
      servos[i].write(90);
      delay(150);          // allow mechanical settling
      servos[i].detach();  // STOP vibration

      targetDown[i] = false;
    }
  }

  // ----------- TIME UP -----------
  if (elapsed >= gameDuration) {
    gameRunning = false;

    for (int i = 0; i < NUM_TARGETS; i++) {
      servos[i].attach(servoPins[i]);
      servos[i].write(180);
      delay(100);
      servos[i].detach();
    }

    lcd.clear();
    lcd.print("Time's Up!");
    lcd.setCursor(0, 1);
    lcd.print("Score: ");
    lcd.print(score);

    playEndBuzzer();
  }
}

// -------------------------------------
// End‑of‑game buzzer pattern
// -------------------------------------
void playEndBuzzer() {
  digitalWrite(buzzerPin, HIGH); delay(1000);
  digitalWrite(buzzerPin, LOW);  delay(250);

  digitalWrite(buzzerPin, HIGH); delay(1000);
  digitalWrite(buzzerPin, LOW);  delay(250);

  digitalWrite(buzzerPin, HIGH); delay(3000);
  digitalWrite(buzzerPin, LOW);
}