#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===================== PINLER =====================
#define TRIG_PIN   9
#define ECHO_PIN   10
#define BUZZER_PIN 3

#define LED_LOW    4   // Alt oktav
#define LED_HIGH   5   // Üst oktav
#define LED_SONG   6   // Şarkı modu
#define LED_IDLE   7   // IDLE / sistem

#define BTN_PIN    2   // Buton (INPUT_PULLUP)
#define TUNE_PIN   A0  // Joystick VRx (ayar)

// ===================== LCD =====================
// Wokwi'de çoğunlukla 0x27. Çalışmazsa 0x3F yap.
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===================== NOTALAR =====================
#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523

#define NOTE_C6  1047
#define NOTE_D6  1175
#define NOTE_E6  1319
#define NOTE_F6  1397
#define NOTE_G6  1568
#define NOTE_A6  1760
#define NOTE_B6  1976
#define NOTE_C7  2093

const int pianoLow[]  = { NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_A4, NOTE_B4, NOTE_C5 };
const int pianoHigh[] = { NOTE_C6, NOTE_D6, NOTE_E6, NOTE_F6, NOTE_G6, NOTE_A6, NOTE_B6, NOTE_C7 };
const char* noteNames[] = { "Do", "Re", "Mi", "Fa", "Sol", "La", "Si", "Do+" };
const int pianoCount = sizeof(pianoLow) / sizeof(pianoLow[0]);

// ===================== ŞARKI (Üsküdar) =====================
const int melody[] = {
  NOTE_G4, NOTE_A4, NOTE_G4, NOTE_F4,
  NOTE_E4, NOTE_F4, NOTE_G4,
  NOTE_A4, NOTE_G4, NOTE_F4,
  NOTE_E4, NOTE_D4,
  NOTE_E4, NOTE_F4, NOTE_G4
};

const int durations[] = {
  350, 350, 350, 350,
  350, 350, 700,
  350, 350, 350,
  350, 700,
  350, 350, 700
};

const int melodyLen = sizeof(melody) / sizeof(melody[0]);

// ===================== MODLAR =====================
enum Mode { AUTO_MODE, PIANO_ONLY, SONG_ONLY };
Mode mode = AUTO_MODE;

// ===================== BUTON DEBOUNCE =====================
bool lastBtn = HIGH;
unsigned long lastBtnMs = 0;
const unsigned long debounceMs = 180;

// ===================== FİLTRE (Exponential Moving Average) =====================
// Pot/joystick ile filtre gücünü ayarlayacağız:
// A0 küçük => daha hızlı tepki (daha az filtre)
// A0 büyük => daha stabil (daha çok filtre)
float emaCm = -1;

// ===================== DURUM =====================
bool songLock = false;
int lastNoteIdx = -1;
bool lastWasHighOct = false;

long readDistanceRawCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;
  return (long)(duration * 0.034 / 2.0);
}

long readDistanceFilteredCm() {
  long cm = readDistanceRawCm();
  if (cm < 0) return -1;

  int tune = analogRead(TUNE_PIN); // 0..1023
  // alpha: 0.15 (hızlı) .. 0.60 (stabil)
  float alpha = 0.15 + (tune / 1023.0) * 0.45;

  if (emaCm < 0) emaCm = (float)cm;
  else emaCm = alpha * emaCm + (1.0 - alpha) * (float)cm;

  return (long)(emaCm + 0.5);
}

int pickNoteIndex(long cm, int minCm, int maxCm) {
  int range = maxCm - minCm;
  int zoneSize = range / pianoCount;
  if (zoneSize < 1) zoneSize = 1;

  int idx = (cm - minCm) / zoneSize;
  if (idx < 0) idx = 0;
  if (idx >= pianoCount) idx = pianoCount - 1;
  return idx;
}

void playSong() {
  // Şarkı çalarken LED_SONG blink
  for (int i = 0; i < melodyLen; i++) {
    digitalWrite(LED_SONG, (i % 2) ? HIGH : LOW);
    tone(BUZZER_PIN, melody[i]);
    delay(durations[i]);
    noTone(BUZZER_PIN);
    delay(60);
  }
  digitalWrite(LED_SONG, HIGH);
}

const char* modeName(Mode m) {
  if (m == AUTO_MODE) return "AUTO";
  if (m == PIANO_ONLY) return "PIANO";
  return "SONG";
}

void setLedsIdle() {
  digitalWrite(LED_IDLE, HIGH);
  digitalWrite(LED_LOW, LOW);
  digitalWrite(LED_HIGH, LOW);
  digitalWrite(LED_SONG, LOW);
}

void setLedsPiano(bool highOct) {
  digitalWrite(LED_IDLE, LOW);
  digitalWrite(LED_SONG, LOW);
  digitalWrite(LED_LOW, highOct ? LOW : HIGH);
  digitalWrite(LED_HIGH, highOct ? HIGH : LOW);
}

void setLedsSong() {
  digitalWrite(LED_IDLE, LOW);
  digitalWrite(LED_LOW, LOW);
  digitalWrite(LED_HIGH, LOW);
  digitalWrite(LED_SONG, HIGH);
}

void lcdShow(long cm, const char* line2) {
  lcd.setCursor(0, 0);
  lcd.print("Dist:");
  lcd.print("    ");
  lcd.setCursor(5, 0);
  if (cm < 0) lcd.print("--");
  else lcd.print(cm);

  lcd.setCursor(10, 0);
  lcd.print("M:");
  lcd.print(modeName(mode));
  if (mode == AUTO_MODE) lcd.print(" "); // hizalama

  lcd.setCursor(0, 1);
  lcd.print("                "); // temizle
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(LED_LOW, OUTPUT);
  pinMode(LED_HIGH, OUTPUT);
  pinMode(LED_SONG, OUTPUT);
  pinMode(LED_IDLE, OUTPUT);

  pinMode(BTN_PIN, INPUT_PULLUP);

  Serial.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Ultrasonic Piano");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(800);
  lcd.clear();

  setLedsIdle();
}

void loop() {
  // ---------- Buton ile mod değiştir ----------
  bool btn = digitalRead(BTN_PIN);
  if (btn != lastBtn) {
    lastBtnMs = millis();
    lastBtn = btn;
  }
  if ((millis() - lastBtnMs) > debounceMs) {
    // butona basıldıysa (LOW)
    static bool pressedHandled = false;
    if (btn == LOW && !pressedHandled) {
      pressedHandled = true;
      // AUTO -> PIANO -> SONG -> AUTO
      if (mode == AUTO_MODE) mode = PIANO_ONLY;
      else if (mode == PIANO_ONLY) mode = SONG_ONLY;
      else mode = AUTO_MODE;

      // mod değişince kilitler sıfırlansın
      songLock = false;
      lastNoteIdx = -1;

      lcdShow(-1, "Mode changed!");
      delay(250);
    }
    if (btn == HIGH) pressedHandled = false;
  }

  long cm = readDistanceFilteredCm();
  Serial.print("Mesafe(cm): ");
  Serial.println(cm);

  if (cm < 0) {
    noTone(BUZZER_PIN);
    setLedsIdle();
    lcdShow(-1, "No signal");
    delay(120);
    return;
  }

  // ---------- Bölge tanımları ----------
  bool inPianoLow  = (cm >= 5   && cm <= 45);
  bool inPianoHigh = (cm >  45  && cm <= 90);
  bool inSongZone  = (cm >= 150 && cm <= 200);

  // ---------- Çalışma mantığı ----------
  // AUTO: şarkı bölgesinde şarkı, piyano bölgesinde piyano, yoksa idle
  // PIANO_ONLY: sadece piyano bölgeleri aktif
  // SONG_ONLY: sadece şarkı bölgesi aktif

  // 1) SONG MODE
  if ((mode == AUTO_MODE && inSongZone) || (mode == SONG_ONLY)) {
    if (mode == SONG_ONLY && !inSongZone) {
      // Song-only ama aralıkta değilse sessiz bekle
      noTone(BUZZER_PIN);
      setLedsSong();
      lcdShow(cm, "Bring to 150-200");
      delay(120);
      return;
    }

    setLedsSong();
    lcdShow(cm, "SONG: Uskudar");

    if (!songLock) {
      songLock = true;
      playSong();
      noTone(BUZZER_PIN);
    }

    // aralıktan çıkınca tekrar çalabilsin (AUTO'da ve SONG_ONLY'de)
    if (!inSongZone) songLock = false;

    delay(80);
    return;
  } else {
    // SONG_ONLY degilse ve song bolgesinde degilsek kilidi kapat
    songLock = false;
  }

  // 2) PIANO MODE
  if ((mode == AUTO_MODE && (inPianoLow || inPianoHigh)) || (mode == PIANO_ONLY)) {
    if (mode == PIANO_ONLY && !(inPianoLow || inPianoHigh)) {
      // Piano-only ama aralıkta değilse sessiz bekle
      noTone(BUZZER_PIN);
      setLedsIdle();
      lcdShow(cm, "Bring to 5-90cm");
      delay(120);
      return;
    }

    bool highOct = inPianoHigh;
    setLedsPiano(highOct);

    int idx;
    if (!highOct) {
      idx = pickNoteIndex(cm, 5, 45);
      tone(BUZZER_PIN, pianoLow[idx]);
    } else {
      idx = pickNoteIndex(cm, 46, 90);
      tone(BUZZER_PIN, pianoHigh[idx]);
    }

    // LCD: Nota + oktav
    char line2[17];
    snprintf(line2, sizeof(line2), "PIANO:%s %s", noteNames[idx], highOct ? "HI" : "LO");
    lcdShow(cm, line2);

    lastNoteIdx = idx;
    lastWasHighOct = highOct;

    delay(60);
    return;
  }

  // 3) IDLE
  noTone(BUZZER_PIN);
  setLedsIdle();
  lcdShow(cm, "IDLE (out range)");
  delay(120);
}
