/*
«Апаратно-програмна реалізація гри “Ping Pong” на базі Arduino та адресних світлодіодів»
 -Натискай кнопку, коли м'ячик потрапив у твою зону
 -Чим ближче до краю стрічки, тим сильніше буде відскік
 -Натиснув поза своєю зоною-програв
 -Пропустив м'ячик-програв
*/

#define LED_PIN 2       // Пін, до якого підключена світлодіодна стрічка
#define LED_NUM 90      // Кількість світлодіодів на стрічці
#define LED_BR 250      // Яскравість стрічки (0-255)

#define B1_PIN 3        // Пін кнопки гравця 1
#define B2_PIN 4        // Пін кнопки гравця 2
#define BUZZ_PIN 5      // Пін зумера для звуків

#define ZONE_SIZE 10    // Розмір зони відбою гравця
#define MIN_SPEED 5     // Мінімальна швидкість м'ячика
#define MAX_SPEED 20    // Максимальна швидкість м'ячика
#define WIN_SCORE 5     // Рахунок для перемоги

// =============================================
#include "FastLED.h"
CRGB leds[LED_NUM]; // Масив для зберігання стану кожного світлодіода

// ========== КЛАС КНОПКИ ==========
// Простий клас для кнопок з антидребезгом
#define BTN_DEB 50      // Затримка антидребезгу, мс
struct Button {
  public:
    Button (byte pin) {       // Ініціалізація кнопки
      _pin = pin;
      pinMode(_pin, INPUT_PULLUP);
    }
    bool click() {            // Перевірка натискання кнопки
      bool btnState = digitalRead(_pin);
      if (!btnState && !_flag && millis()-_tmr >= BTN_DEB) {
        _flag = true;
        _tmr = millis();
        return true;          // Натиснули кнопку
      }
      if (btnState && _flag && millis()-_tmr >= BTN_DEB) {
        _flag = false;
        _tmr = millis();
      }
      return false;           // Кнопка не натиснута
    }
    uint32_t _tmr;
    byte _pin;
    bool _flag;
};

Button b1(B1_PIN); // Кнопка гравця 1
Button b2(B2_PIN); // Кнопка гравця 2

// ============ НАЛАШТУВАННЯ =============
void setup() {
  FastLED.addLeds<WS2812, LED_PIN, GRB>(leds, LED_NUM); // Ініціалізація стрічки
  FastLED.setBrightness(LED_BR);                         // Встановлюємо яскравість
  pinMode(BUZZ_PIN, OUTPUT);                             // Пін для зумера
  newGame();                                             // Починаємо нову гру
}

// ========== ЗМІННІ ==========
int pos = 0;          // Позиція м'ячика (з множником 10 для точності)
int spd;              // Швидкість м'ячика
byte score1 = 0, score2 = 0; // Рахунок гравців
uint32_t tmr;         // Таймер для руху м'ячика

// ============= ГОЛОВНИЙ ЦИКЛ =============
void loop() {
  poolButtons();      // Перевірка натискань кнопок
  gameRoutine();      // Основна логіка гри
}

// ========= ОПИТ КНОПОК =========
void poolButtons() {
  if (b1.click()) {                            // Якщо гравець 1 натиснув кнопку
    if (pos >= ZONE_SIZE * 10) gameOver(0);    // М'яч поза зоною-гравець 1 програв
    else {                                     // М'яч у зоні-відбив
      tone(BUZZ_PIN, 1200, 60);               // Звук відбою
      spd = map(pos, ZONE_SIZE * 10, 0, MIN_SPEED, MAX_SPEED); // Змінюємо швидкість
    }
  }

  if (b2.click()) {                            // Аналогічно для гравця 2
    if (pos < (LED_NUM-ZONE_SIZE) * 10) gameOver(1);
    else {
      tone(BUZZ_PIN, 1200, 60);
      spd = map(pos, (LED_NUM-ZONE_SIZE) * 10, LED_NUM * 10, -MIN_SPEED, -MAX_SPEED);
    }
  }
}

// ========= ЗАЛИВКА ЗОН =========
void fillZones(CRGB color1, CRGB color2) {
  // Заливка кінців стрічки кольорами гравців
  for (int i = 0; i < ZONE_SIZE; i++) {
    leds[i] = color1;
    leds[LED_NUM-i-1] = color2;
  }
}

// ========= МИГАТИ І ПИСКАТИ =========
void blinkTone(CRGB color1, CRGB color2, int freq, int del) {
  fillZones(color1, color2);    // Залити зони
  FastLED.show();               // Показати стрічку
  tone(BUZZ_PIN, freq);         // Включити звук
  delay(del);                   // Чекати
  noTone(BUZZ_PIN);             // Вимкнути звук
  fillZones(0, 0);              // Вимкнути кольори
  FastLED.show();
  delay(del);
}

// =========== ПРОГРАШ ===========
void gameOver(byte player) {
  newRound();    // Почати новий раунд

  if (player == 0) { // Якщо програв гравець 1
    score2++;
    if (score2 == WIN_SCORE) {  // Гравець 2 переміг
      score1 = score2 = 0;      // Обнуляємо рахунок
      blinkTone(CRGB::Black, CRGB::Green, 600, 200); // Світловий сигнал перемоги
      blinkTone(CRGB::Black, CRGB::Green, 600, 200);
      blinkTone(CRGB::Black, CRGB::Green, 600, 200);
      delay(500);
      newGame();  // Нова гра
    } else blinkTone(CRGB::Red, CRGB::Green, 200, 500);   // Червоний біп для гравця 1
  } else { // Якщо програв гравець 2
    score1++;
    if (score1 == WIN_SCORE) {  // Гравець 1 переміг
      score1 = score2 = 0;
      blinkTone(CRGB::Green, CRGB::Black, 600, 200);
      blinkTone(CRGB::Green, CRGB::Black, 600, 200);
      blinkTone(CRGB::Green, CRGB::Black, 600, 200);
      delay(500);
      newGame();
    } else blinkTone(CRGB::Green, CRGB::Red, 200, 500);  // Червоний біп для гравця 2
  }
}

// ============== НОВА ГРА ==============
void newGame() {
  blinkTone(CRGB::Red, CRGB::Red, 300, 300);       // Підготовка: червоний
  blinkTone(CRGB::Yellow, CRGB::Yellow, 300, 300); // Підготовка: жовтий
  blinkTone(CRGB::Green, CRGB::Green, 600, 300);   // Підготовка: зелений
  fillZones(CRGB::Green, CRGB::Green);             // Встановлюємо зелений для зон
  FastLED.show();
  randomSeed(millis()); // Робимо випадкові числа більш випадковими
  newRound();           // Починаємо перший раунд
}

// ============== НОВИЙ РАУНД ==============
void newRound() {
  spd = random(0, 2) ? MIN_SPEED : -MIN_SPEED;  // Випадковий напрямок м'ячика
  pos = (LED_NUM * 10) / 2;                     // М'яч у центрі стрічки
}

// ============== ГРА ============
void gameRoutine() {
  if (millis()-tmr >= 10) {   // Кожні 10 мс рухаємо м'яч
    tmr = millis();
    pos += spd;

    if (pos < 0) {               // Вилетів зліва
      gameOver(0);               // Гравець 1 програв
      return;
    }

    if (pos >= LED_NUM * 10) {   // Вилетів справа
      gameOver(1);               // Гравець 2 програв
      return;
    }

    FastLED.clear();
    fillZones(CRGB::Green, CRGB::Green);  // Показуємо зони гравців
    leds[pos / 10] = CRGB::Cyan;          // Малюємо м'ячик
    FastLED.show();
  }

}