#include "ArduinoGraphics.h"
#include "Arduino_LED_Matrix.h"

ArduinoLEDMatrix matrix;

const int BUF_SIZE = 64;
char lineBuffer[BUF_SIZE];
int lineIndex = 0;

const int GreenLED = 5;
const int BlueLED = 3;
const int RedLED = 6;

const int BUTTON_PIN = 12;
volatile bool newGameRequested = false;
unsigned long lastDebounceTime = 0;
const unsigned long DEBOUNCE_DELAY = 300;

const unsigned long COLOR_ON_MS = 500;
const unsigned long BLACKOUT_MS = 200;

const char* COLOR_NAMES[] = {"RED", "BLUE", "GREEN", "YELLOW", "WHITE"};
const int NUM_COLORS = 5;

void buttonISR() {
  newGameRequested = true;
}

void setup() {
  analogWrite(GreenLED, 255);
  analogWrite(BlueLED, 255);
  analogWrite(RedLED, 255);

  Serial.begin(115200);
  matrix.begin();

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);

  showTextScroll("READY?");
}

void loop() {
  if (newGameRequested) {
    newGameRequested = false;
    if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
      Serial.println("NEWGAME");
      lastDebounceTime = millis();
    }
  }

  while (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      if (lineIndex > 0) {
        lineBuffer[lineIndex] = '\0';
        handleCommand(lineBuffer);
        lineIndex = 0;
      }
    } else {
      if (lineIndex < BUF_SIZE - 1) {
        lineBuffer[lineIndex++] = c;
      }
    }
  }
}

void handleCommand(char* cmd) {
  if (cmd[0] == 'P' && cmd[1] == ':') {
    char* token = strtok(cmd + 2, ",");
    int count = 1;
    
    while (token != NULL) {
      int colorIdx = atoi(token);
      showNumberStatic(count);
      setColorLED(colorIdx);
      delay(COLOR_ON_MS);
      turnOffLED();
      clearMatrix();
      delay(BLACKOUT_MS);
      
      token = strtok(NULL, ",");
      count++;
    }
    showTextStatic("GO!");
  }
  else if (cmd[0] == 'O') {
    clearMatrix();
    showTextStatic("OK!");
    delay(500);
    clearMatrix();
  }
  else if (cmd[0] == 'X') {
    gameOverSequence();
  }
  else if (cmd[0] == 'C') {
    gameClear();
  }
}

void gameOverSequence() {
  showTextScroll("GAME OVER");
  for (int i = 0; i < 3; i++) {
    analogWrite(RedLED, 255-191);
    analogWrite(GreenLED, 255-0);
    analogWrite(BlueLED, 255-0);
    delay(300);
    turnOffLED();
    delay(300);
  }
}

void gameClear() {
  showTextScroll("CLEAR!");
  for (int i = 0; i < 3; i++) {
    setColorLED(random(0, NUM_COLORS));
    delay(200);
  }
  turnOffLED();
}

void setColorLED(int colorIndex) {
  switch (colorIndex) {
    case 0:  // RED
      analogWrite(GreenLED, 255-0);
      analogWrite(BlueLED, 255-0);
      analogWrite(RedLED, 0);
      break;
    case 1:  // BLUE
      analogWrite(GreenLED, 255-0);
      analogWrite(BlueLED, 0);
      analogWrite(RedLED, 255-0);
      break;
    case 2:  // GREEN
      analogWrite(GreenLED, 0);
      analogWrite(BlueLED, 255-0);
      analogWrite(RedLED, 255-0);
      break;
    case 3:  // YELLOW
      analogWrite(GreenLED, 255-255);
      analogWrite(BlueLED, 255-0);
      analogWrite(RedLED, 255-255);
      break;
    case 4:  // WHITE
      analogWrite(GreenLED, 255-255);
      analogWrite(BlueLED, 255-255);
      analogWrite(RedLED, 255-155);
      break;
  }
}

void turnOffLED() {
  analogWrite(GreenLED, 255);
  analogWrite(BlueLED, 255);
  analogWrite(RedLED, 255);
}

void showTextScroll(const char* text) {
  char spaced[BUF_SIZE + 5];
  snprintf(spaced, sizeof(spaced), "     %s", text);
  matrix.beginDraw();
  matrix.stroke(0xFFFFFFFF);
  matrix.textScrollSpeed(80);
  matrix.textFont(Font_5x7);
  matrix.beginText(0, 1, 0xFFFFFF);
  matrix.println(spaced);
  matrix.endText(SCROLL_LEFT);
  matrix.endDraw();
}

void showTextStatic(const char* text) {
  matrix.beginDraw();
  matrix.stroke(0xFFFFFFFF);
  matrix.textFont(Font_5x7);
  matrix.beginText(1, 1, 0xFFFFFF);
  matrix.println(text);
  matrix.endText();
  matrix.endDraw();
}

void showNumberStatic(int num) {
  char buf[4];
  snprintf(buf, sizeof(buf), "%d", num);
  showTextStatic(buf);
}

void clearMatrix() {
  matrix.beginDraw();
  matrix.clear();
  matrix.endDraw();
}
