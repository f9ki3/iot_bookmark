#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>

LiquidCrystal_I2C lcd(0x20, 16, 2);

const int BTN1 = 2;
const int BTN2 = 3;
const int BTN3 = 4;

enum Screen { SCREEN_MENU, SCREEN_PAGE_TRACK, SCREEN_TIMER, SCREEN_SAVED };
Screen currentScreen = SCREEN_MENU;

int menuIndex = 0;
int pageValue = 1;
int savedPage = 1;
const int EEPROM_ADDR_PAGE = 0;

bool timerRunning = false;
unsigned long timerStartMillis = 0;
unsigned long timerElapsedMillis = 0;

bool lastB1 = HIGH, lastB2 = HIGH, lastB3 = HIGH;
unsigned long lastRender = 0;
const unsigned long renderIntervalMs = 250; 

// --- FIXED ANIMATION FUNCTION ---
void bootAnimation() {
  lcd.clear();
  
  // 1. Typewriter effect for Title
  String title = "IOT Bookmark";
  lcd.setCursor(2, 0); 
  for (int i = 0; i < title.length(); i++) {
    lcd.print(title[i]);
    delay(100); 
  }

  // 2. Sliding animation for Credit (Fixed "Double 3" issue)
  String credit = "by f9ki3";
  int textLen = credit.length();
  
  for (int i = 15; i >= 4; i--) {
    lcd.setCursor(i, 1);
    lcd.print(credit);
    
    // As it slides left, we must clear the spot immediately to the right
    // We check if (i + textLen) is within the 16-character boundary (0-15)
    if (i + textLen <= 15) {
      lcd.setCursor(i + textLen, 1);
      lcd.print(" "); 
    }
    
    delay(60); 
  }
  
  delay(1500); 
  lcd.clear();
}

bool pressed(int pin, bool &lastState) {
  bool reading = digitalRead(pin);
  if (reading != lastState) {
    delay(30);
    if (digitalRead(pin) == LOW && lastState == HIGH) {
      lastState = LOW;
      return true;
    }
  }
  lastState = reading;
  return false;
}

void loadData() {
  EEPROM.get(EEPROM_ADDR_PAGE, savedPage);
  if (savedPage < 1 || savedPage > 999) savedPage = 1;
  pageValue = savedPage;
}

void updateTimerDisplay() {
  unsigned long totalMs = timerElapsedMillis;
  if (timerRunning) totalMs += (millis() - timerStartMillis);
  
  unsigned long seconds = totalMs / 1000;
  int hh = seconds / 3600;
  int mm = (seconds % 3600) / 60;
  int ss = seconds % 60;

  char buf[17];
  sprintf(buf, " %02d:%02d:%02d  [%s]", hh, mm, ss, timerRunning ? "RUN" : "PAU");
  lcd.setCursor(0, 1);
  lcd.print(buf);
}

void drawUI() {
  switch (currentScreen) {
    case SCREEN_MENU:
      lcd.setCursor(0, 0);
      lcd.print(menuIndex == 0 ? "> Page Track    " : "  Page Track    ");
      lcd.setCursor(0, 1);
      lcd.print(menuIndex == 1 ? "> Reading Timer " : "  Reading Timer ");
      break;

    case SCREEN_PAGE_TRACK:
      lcd.setCursor(0, 0);
      lcd.print("--- PAGE TRACK ---");
      lcd.setCursor(0, 1);
      lcd.print("Pg: ");
      lcd.print(pageValue);
      lcd.print("      - S +  "); 
      break;

    case SCREEN_TIMER:
      lcd.setCursor(0, 0);
      lcd.print(" READING TIMER  ");
      updateTimerDisplay();
      break;

    case SCREEN_SAVED:
      lcd.setCursor(0, 0);
      lcd.print("  PAGE SAVED!   ");
      lcd.setCursor(0, 1);
      lcd.print("Current: ");
      lcd.print(savedPage);
      lcd.print("      ");
      break;
  }
}

void refreshToMenu() {
  lcd.clear();
  currentScreen = SCREEN_MENU;
  drawUI();
}

void setup() {
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(BTN3, INPUT_PULLUP);
  
  lcd.init();
  lcd.backlight();
  
  bootAnimation(); 
  
  loadData();
  refreshToMenu();
}

void loop() {
  bool b1 = pressed(BTN1, lastB1);
  bool b2 = pressed(BTN2, lastB2);
  bool b3 = pressed(BTN3, lastB3);

  if (currentScreen == SCREEN_MENU) {
    if (b1 || b3) {
      menuIndex = (menuIndex == 0) ? 1 : 0;
      drawUI();
    }
    if (b2) {
      lcd.clear();
      currentScreen = (menuIndex == 0) ? SCREEN_PAGE_TRACK : SCREEN_TIMER;
      drawUI();
    }
  }

  else if (currentScreen == SCREEN_PAGE_TRACK) {
    if (b1) { if(pageValue > 1) pageValue--; drawUI(); }
    if (b3) { if(pageValue < 999) pageValue++; drawUI(); }
    if (b2) {
      savedPage = pageValue;
      EEPROM.put(EEPROM_ADDR_PAGE, savedPage);
      currentScreen = SCREEN_SAVED;
      drawUI();
      delay(1200);
      refreshToMenu();
    }
  }

  else if (currentScreen == SCREEN_TIMER) {
    if (b1) {
      if (!timerRunning) {
        timerStartMillis = millis();
        timerRunning = true;
      } else {
        timerElapsedMillis += (millis() - timerStartMillis);
        timerRunning = false;
      }
      drawUI();
    }
    if (b2) {
      timerRunning = false;
      timerElapsedMillis = 0;
      drawUI();
    }
    if (b3) {
      timerRunning = false;
      timerElapsedMillis = 0; 
      refreshToMenu();
    }

    if (currentScreen == SCREEN_TIMER && (millis() - lastRender >= renderIntervalMs)) {
      lastRender = millis();
      updateTimerDisplay();
    }
  }
}