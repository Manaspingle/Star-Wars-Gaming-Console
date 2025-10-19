/*
 * STAR WARS SHOOTING GAME - Arduino Nano
 * Components: OLED Display (128x64), 3 Push Buttons, Buzzer
 * 
 * Wiring:
 * OLED: SDA -> A4, SCL -> A5, VCC -> 5V, GND -> GND
 * Button 1 (LEFT): Pin 2 -> GND (with internal pullup)
 * Button 2 (SHOOT): Pin 3 -> GND (with internal pullup)
 * Button 3 (RIGHT): Pin 4 -> GND (with internal pullup)
 * Buzzer: Pin 9 -> Buzzer (+), GND -> Buzzer (-)
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Pin definitions
#define BTN_LEFT 2
#define BTN_SHOOT 3
#define BTN_RIGHT 4
#define BUZZER 9

// Game constants
#define MAX_LIVES 5
#define MAX_BULLETS 5
#define MAX_ENEMIES 3
#define PLAYER_Y 54

// Structures
struct Bullet {
  int x, y;
  bool active;
  bool fromPlayer;
};

struct Enemy {
  int x, y;
  bool active;
  int direction; // 1 for right, -1 for left
  int speed;
  unsigned long lastShot;
};

// Game variables
int playerX = 60;
int score = 0;
int lives = MAX_LIVES;
int level = 1;
unsigned long lastLevelUp = 0;
unsigned long gameStartTime = 0;
int difficulty = 1000; // Enemy shoot delay in ms

Bullet bullets[MAX_BULLETS];
Enemy enemies[MAX_ENEMIES];

bool gameOver = false;
bool gameStarted = false;

// Function declarations
void initGame();
void updateGame();
void drawGame();
void handleInput();
void shootBullet(int x, int y, bool fromPlayer);
void updateBullets();
void updateEnemies();
void spawnEnemy();
void checkCollisions();
void playTone(int freq, int duration);
void showStartScreen();
void showGameOver();

void setup() {
  // Initialize display
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for(;;);
  }
  
  // Initialize pins
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_SHOOT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  
  randomSeed(analogRead(A0));
  
  display.clearDisplay();
  display.display();
  
  showStartScreen();
}

void loop() {
  if (!gameStarted) {
    if (digitalRead(BTN_SHOOT) == LOW) {
      delay(200);
      gameStarted = true;
      initGame();
      playTone(1000, 100);
    }
    return;
  }
  
  if (gameOver) {
    showGameOver();
    if (digitalRead(BTN_SHOOT) == LOW) {
      delay(200);
      gameOver = false;
      gameStarted = false;
      showStartScreen();
    }
    return;
  }
  
  handleInput();
  updateGame();
  drawGame();
  
  delay(50); // Game loop delay
}

void initGame() {
  playerX = 60;
  score = 0;
  lives = MAX_LIVES;
  level = 1;
  difficulty = 1000;
  gameOver = false;
  gameStartTime = millis();
  lastLevelUp = millis();
  
  // Clear bullets
  for (int i = 0; i < MAX_BULLETS; i++) {
    bullets[i].active = false;
  }
  
  // Initialize enemies
  for (int i = 0; i < MAX_ENEMIES; i++) {
    enemies[i].active = false;
  }
  
  // Spawn initial enemies
  for (int i = 0; i < 2; i++) {
    spawnEnemy();
  }
}

void showStartScreen() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);
  display.setCursor(10, 5);
  display.println(F("STAR WARS"));
  
  display.setTextSize(1);
  display.setCursor(20, 25);
  display.println(F("SPACE BATTLE"));
  
  display.setCursor(15, 45);
  display.println(F("Press SHOOT to"));
  display.setCursor(35, 55);
  display.println(F("START"));
  
  display.display();
}

void showGameOver() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);
  display.setCursor(10, 10);
  display.println(F("GAME OVER"));
  
  display.setTextSize(1);
  display.setCursor(25, 35);
  display.print(F("Score: "));
  display.println(score);
  
  display.setCursor(25, 45);
  display.print(F("Level: "));
  display.println(level);
  
  display.setCursor(10, 55);
  display.println(F("SHOOT to restart"));
  
  display.display();
}

void handleInput() {
  static unsigned long lastShot = 0;
  
  // Move left
  if (digitalRead(BTN_LEFT) == LOW && playerX > 5) {
    playerX -= 3;
  }
  
  // Move right
  if (digitalRead(BTN_RIGHT) == LOW && playerX < SCREEN_WIDTH - 10) {
    playerX += 3;
  }
  
  // Shoot
  if (digitalRead(BTN_SHOOT) == LOW && millis() - lastShot > 300) {
    shootBullet(playerX + 2, PLAYER_Y - 4, true);
    playTone(800, 50);
    lastShot = millis();
  }
}

void shootBullet(int x, int y, bool fromPlayer) {
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (!bullets[i].active) {
      bullets[i].x = x;
      bullets[i].y = y;
      bullets[i].active = true;
      bullets[i].fromPlayer = fromPlayer;
      break;
    }
  }
}

void updateGame() {
  // Check for level up every 30 seconds
  if (millis() - lastLevelUp > 30000) {
    level++;
    lastLevelUp = millis();
    difficulty = max(200, difficulty - 150); // Increase difficulty
    playTone(1200, 200);
  }
  
  updateBullets();
  updateEnemies();
  checkCollisions();
}

void updateBullets() {
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (bullets[i].active) {
      if (bullets[i].fromPlayer) {
        bullets[i].y -= 4; // Player bullets go up
        if (bullets[i].y < 0) {
          bullets[i].active = false;
        }
      } else {
        bullets[i].y += 3; // Enemy bullets go down
        if (bullets[i].y > SCREEN_HEIGHT) {
          bullets[i].active = false;
        }
      }
    }
  }
}

void updateEnemies() {
  // Spawn new enemies
  int activeEnemies = 0;
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i].active) activeEnemies++;
  }
  
  if (activeEnemies < 2 + (level / 3)) {
    spawnEnemy();
  }
  
  // Update enemy positions and shooting
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i].active) {
      // Move enemy left or right
      enemies[i].x += enemies[i].direction * enemies[i].speed;
      
      // Bounce off walls
      if (enemies[i].x <= 2) {
        enemies[i].x = 2;
        enemies[i].direction = 1; // Move right
      } else if (enemies[i].x >= SCREEN_WIDTH - 10) {
        enemies[i].x = SCREEN_WIDTH - 10;
        enemies[i].direction = -1; // Move left
      }
      
      // Enemy shooting
      if (millis() - enemies[i].lastShot > difficulty) {
        shootBullet(enemies[i].x + 2, enemies[i].y + 5, false);
        playTone(400, 50);
        enemies[i].lastShot = millis();
      }
    }
  }
}

void spawnEnemy() {
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (!enemies[i].active) {
      enemies[i].x = random(10, SCREEN_WIDTH - 15);
      enemies[i].y = random(12, 25);
      enemies[i].active = true;
      enemies[i].direction = (random(0, 2) == 0) ? -1 : 1; // Random direction
      enemies[i].speed = 1 + (level / 3); // Speed increases with level
      enemies[i].lastShot = millis();
      break;
    }
  }
}

void checkCollisions() {
  // Check player bullets hitting enemies
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (bullets[i].active && bullets[i].fromPlayer) {
      for (int j = 0; j < MAX_ENEMIES; j++) {
        if (enemies[j].active) {
          if (bullets[i].x >= enemies[j].x && bullets[i].x <= enemies[j].x + 8 &&
              bullets[i].y >= enemies[j].y && bullets[i].y <= enemies[j].y + 5) {
            bullets[i].active = false;
            enemies[j].active = false;
            score += 10 * level;
            playTone(1500, 100);
          }
        }
      }
    }
  }
  
  // Check enemy bullets hitting player
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (bullets[i].active && !bullets[i].fromPlayer) {
      if (bullets[i].x >= playerX && bullets[i].x <= playerX + 8 &&
          bullets[i].y >= PLAYER_Y && bullets[i].y <= PLAYER_Y + 5) {
        bullets[i].active = false;
        lives--;
        playTone(200, 300);
        
        if (lives <= 0) {
          gameOver = true;
        }
      }
    }
  }
}

void drawGame() {
  display.clearDisplay();
  
  // Draw HUD
  display.setTextSize(1);
  display.setTextColor(WHITE);
  
  // Level
  display.setCursor(0, 0);
  display.print(F("L:"));
  display.print(level);
  
  // Score
  display.setCursor(35, 0);
  display.print(F("S:"));
  display.print(score);
  
  // Lives
  display.setCursor(95, 0);
  display.print(F("HP:"));
  for (int i = 0; i < lives; i++) {
    display.fillRect(115 + (i * 3), 1, 2, 5, WHITE);
  }
  
  // Divider line
  display.drawLine(0, 9, SCREEN_WIDTH, 9, WHITE);
  
  // Draw player (X-Wing style)
  display.fillRect(playerX, PLAYER_Y, 5, 6, WHITE);
  display.drawPixel(playerX - 1, PLAYER_Y + 2, WHITE);
  display.drawPixel(playerX + 6, PLAYER_Y + 2, WHITE);
  display.drawPixel(playerX + 2, PLAYER_Y - 1, WHITE);
  
  // Draw enemies (TIE Fighter style) - they move left-right
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i].active) {
      display.fillRect(enemies[i].x, enemies[i].y, 5, 5, WHITE);
      display.drawPixel(enemies[i].x - 1, enemies[i].y + 2, WHITE);
      display.drawPixel(enemies[i].x + 6, enemies[i].y + 2, WHITE);
    }
  }
  
  // Draw bullets
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (bullets[i].active) {
      if (bullets[i].fromPlayer) {
        display.drawLine(bullets[i].x, bullets[i].y, bullets[i].x, bullets[i].y - 2, WHITE);
      } else {
        display.drawLine(bullets[i].x, bullets[i].y, bullets[i].x, bullets[i].y + 2, WHITE);
      }
    }
  }
  
  display.display();
}

void playTone(int freq, int duration) {
  tone(BUZZER, freq, duration);
}
