#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Set the LCD I2C address (change 0x27 to 0x3F if needed)
const uint8_t LCD_ADDR = 0x27;
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

// Pin definitions
const int BUTTON_PIN = 4;      // 2-pin button connected between GPIO 4 (D4) and GND
const int BUZZER_PIN = 25;     // Buzzer (+) on GPIO 25 (D25), (-) on GND

// Distance goal in meters to trigger the ending scene
const int TARGET_METERS = 200;

// Speed settings (lower = faster)
const int START_SPEED = 160;
const int MIN_SPEED = 80;
const int SPEED_STEP = 6;

// Custom character bitmaps
byte dinoRight[8] = {
  B00111,
  B00101,
  B00111,
  B10110,
  B11111,
  B01110,
  B01010,
  B01010
};

byte dinoLeft[8] = {
  B11100,
  B10100,
  B11100,
  B01101,
  B11111,
  B01110,
  B01010,
  B01010
};

byte cactusChar[8] = {
  B00100,
  B00101,
  B10101,
  B10111,
  B11100,
  B00100,
  B00100,
  B00100
};

byte dragonChar[8] = {
  B00100,
  B01110,
  B11111,
  B00100,
  B11110,
  B01111,
  B00110,
  B00000
};

byte heartChar[8] = {
  B00000,
  B01010,
  B11111,
  B11111,
  B01110,
  B00100,
  B00000,
  B00000
};

// Game state variables
int dinoRow = 1;               // 1 = ground, 0 = jumping
int obsCol = 15;               // Current obstacle column
int obsType = 0;               // 0 = single cactus, 1 = double cactus, 2 = low dragon
int meters = 0;                // Distance traveled in meters
bool isJumping = false;
bool gameOver = false;

unsigned long lastMoveTime = 0;
unsigned long jumpStartTime = 0;
int gameSpeed = START_SPEED;
int jumpDuration = 600;

// Returns true when GPIO 4 reads LOW (button pressed to GND) OR Serial sends a key
bool checkInput() {
  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(15); // Debounce filter
    if (digitalRead(BUTTON_PIN) == LOW) {
      Serial.println(">> Input: GPIO 4 Button (LOW)");
      return true;
    }
  }
  if (Serial.available() > 0) {
    delay(5);
    while (Serial.available() > 0) {
      Serial.read();
    }
    Serial.println(">> Input: Serial Monitor");
    return true;
  }
  return false;
}

void printSerialFrame(const char* row0, const char* row1) {
  Serial.println("+----------------+");
  Serial.print("|");
  Serial.print(row0);
  Serial.println("|");
  Serial.print("|");
  Serial.print(row1);
  Serial.println("|");
  Serial.println("+----------------+");
}

void setup() {
  Serial.begin(115200);
  delay(500);

  // Internal pull-up keeps GPIO 4 HIGH until button connects it to GND
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  randomSeed(esp_random());

  Wire.begin(21, 22); // SDA = GPIO 21, SCL = GPIO 22

  Wire.beginTransmission(LCD_ADDR);
  if (Wire.endTransmission() == 0) {
    Serial.print("[OK] I2C LCD detected at 0x");
    Serial.println(LCD_ADDR, HEX);
  } else {
    Serial.print("[WARN] No I2C LCD found at 0x");
    Serial.print(LCD_ADDR, HEX);
    Serial.println(" - playing in Serial Monitor mode (check wiring or try 0x3F).");
  }

  lcd.init();
  lcd.backlight();

  // Load custom sprites
  lcd.createChar(0, dinoRight);
  lcd.createChar(1, dinoLeft);
  lcd.createChar(2, cactusChar);
  lcd.createChar(3, dragonChar);
  lcd.createChar(4, heartChar);

  showStartScreen();
}

void loop() {
  if (gameOver) {
    if (checkInput()) {
      while (digitalRead(BUTTON_PIN) == LOW) {
        delay(10);
      }
      delay(150);
      resetGame();
    }
    return;
  }

  unsigned long currentTime = millis();

  // Handle Jump Input
  if (checkInput() && !isJumping) {
    isJumping = true;
    dinoRow = 0;
    jumpStartTime = currentTime;
    jumpDuration = (gameSpeed * 3) + 120;
    tone(BUZZER_PIN, 1000, 80);
    drawGame();
  }

  // Handle Landing
  if (isJumping && (currentTime - jumpStartTime >= (unsigned long)jumpDuration)) {
    isJumping = false;
    dinoRow = 1;
    drawGame();
  }

  // Move Obstacle & Update Distance
  if (currentTime - lastMoveTime >= (unsigned long)gameSpeed) {
    lastMoveTime = currentTime;
    obsCol--;
    meters++;

    // Chime every 25 meters
    if (meters % 25 == 0) {
      tone(BUZZER_PIN, 1500, 40);
      Serial.print("*** Milestone: ");
      Serial.print(meters);
      Serial.println("M ***");
    }

    // Check Collisions (Dino is at column 2)
    bool hit = false;
    if (obsType == 0 && obsCol == 2 && dinoRow == 1) {
      hit = true;
    } else if (obsType == 1 && (obsCol == 2 || obsCol + 1 == 2) && dinoRow == 1) {
      hit = true;
    } else if (obsType == 2 && obsCol == 2 && dinoRow == 0) {
      hit = true;
    }

    if (hit) {
      triggerGameOver();
      return;
    }

    if (meters >= TARGET_METERS) {
      playEndingScene();
      return;
    }

    int obsWidth = (obsType == 1) ? 2 : 1;

    if (obsCol + obsWidth - 1 < 0) {
      spawnObstacle();
      if (gameSpeed > MIN_SPEED) {
        gameSpeed = max(MIN_SPEED, gameSpeed - SPEED_STEP);
      }
    }

    drawGame();
  }
}

void spawnObstacle() {
  obsCol = 15;
  obsType = random(0, 3);
}

void drawGame() {
  lcd.clear();

  char row0[17];
  char row1[17];
  memset(row0, ' ', 16);
  memset(row1, ' ', 16);
  row0[16] = '\0';
  row1[16] = '\0';

  char meterBuf[8];
  snprintf(meterBuf, sizeof(meterBuf), "%dM", meters);
  int len = strlen(meterBuf);
  int startCol = 16 - len;
  if (startCol < 0) startCol = 0;

  lcd.setCursor(startCol, 0);
  lcd.print(meterBuf);
  for (int i = 0; i < len && (startCol + i) < 16; i++) {
    row0[startCol + i] = meterBuf[i];
  }

  lcd.setCursor(2, dinoRow);
  lcd.write(byte(0));
  if (dinoRow == 0) {
    row0[2] = 'D';
  } else {
    row1[2] = 'D';
  }

  if (obsType == 0) {
    if (obsCol >= 0 && obsCol < 16) {
      lcd.setCursor(obsCol, 1);
      lcd.write(byte(2));
      row1[obsCol] = 'C';
    }
  } else if (obsType == 1) {
    if (obsCol >= 0 && obsCol < 16) {
      lcd.setCursor(obsCol, 1);
      lcd.write(byte(2));
      row1[obsCol] = 'C';
    }
    if (obsCol + 1 >= 0 && obsCol + 1 < 16) {
      lcd.setCursor(obsCol + 1, 1);
      lcd.write(byte(2));
      row1[obsCol + 1] = 'C';
    }
  } else if (obsType == 2) {
    if (obsCol >= 0 && obsCol < 16) {
      lcd.setCursor(obsCol, 0);
      lcd.write(byte(3));
      row0[obsCol] = 'W';
    }
  }

  printSerialFrame(row0, row1);
}

void playEndingScene() {
  Serial.println("\n=== 200M REACHED: ENDING SCENE ===");

  for (int pos = 2; pos <= 7; pos++) {
    lcd.clear();
    char row0[17], row1[17];
    memset(row0, ' ', 16);
    memset(row1, ' ', 16);
    row0[16] = '\0';
    row1[16] = '\0';

    lcd.setCursor(12, 1);
    lcd.write(byte(1));
    row1[12] = 'd';

    lcd.setCursor(14, 1);
    lcd.write(byte(0));
    row1[14] = 'D';

    lcd.setCursor(13, 0);
    lcd.write(byte(4));
    row0[13] = 'H';

    lcd.setCursor(pos, 1);
    lcd.write(byte(0));
    row1[pos] = 'D';

    printSerialFrame(row0, row1);
    delay(250);
  }

  Serial.println("Our dino saw them... turning back...");
  tone(BUZZER_PIN, 523, 200);
  delay(250);
  tone(BUZZER_PIN, 392, 350);
  delay(600);

  for (int pos = 7; pos >= 0; pos--) {
    lcd.clear();
    char row0[17], row1[17];
    memset(row0, ' ', 16);
    memset(row1, ' ', 16);
    row0[16] = '\0';
    row1[16] = '\0';

    lcd.setCursor(12, 1);
    lcd.write(byte(1));
    row1[12] = 'd';

    lcd.setCursor(14, 1);
    lcd.write(byte(0));
    row1[14] = 'D';

    lcd.setCursor(13, 0);
    lcd.write(byte(4));
    row0[13] = 'H';

    lcd.setCursor(pos, 1);
    lcd.write(byte(1));
    row1[pos] = '<';

    printSerialFrame(row0, row1);
    tone(BUZZER_PIN, 300, 40);
    delay(250);
  }

  gameOver = true;
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("DINO RETURNED...");
  lcd.setCursor(2, 1);
  lcd.print("Dist: ");
  lcd.print(meters);
  lcd.print("M");

  Serial.println("\nDINO RETURNED...");
  Serial.print("Final Distance: ");
  Serial.print(meters);
  Serial.println("M");
  Serial.println("Press GPIO 4 button or send any key to play again.");
}

void showStartScreen() {
  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print("DINO GAME!");
  lcd.setCursor(1, 1);
  lcd.print("Press to Start");

  Serial.println("\n=============================");
  Serial.println("         DINO GAME!          ");
  Serial.println("Press GPIO 4 button OR send  ");
  Serial.println("any key in Serial to Start...");
  Serial.println("=============================");

  while (!checkInput()) {
    delay(10);
  }
  tone(BUZZER_PIN, 1200, 100);
  while (digitalRead(BUTTON_PIN) == LOW) {
    delay(10);
  }
  delay(150);
  resetGame();
}

void triggerGameOver() {
  gameOver = true;

  tone(BUZZER_PIN, 400, 150);
  delay(180);
  tone(BUZZER_PIN, 250, 300);

  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print("GAME OVER!");
  lcd.setCursor(2, 1);
  lcd.print("Dist: ");
  lcd.print(meters);
  lcd.print("M");

  Serial.println("\n========= GAME OVER! =========");
  Serial.print("Distance: ");
  Serial.print(meters);
  Serial.println("M");
  Serial.println("Press GPIO 4 button or send any key to Restart.");
}

void resetGame() {
  dinoRow = 1;
  meters = 0;
  gameSpeed = START_SPEED;
  isJumping = false;
  gameOver = false;
  spawnObstacle();
  lastMoveTime = millis();
  Serial.println("\n--- Game Started! ---");
  drawGame();
}