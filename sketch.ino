// =====================
//  TEMASSIZ MINI PIYANO + SARKI MODU
//  Piyano: 5-45 cm (Do-Re-Mi-Fa-Sol-La-Si-Do)
//  Sarki: 150-200 cm (Üsküdar’a Gider İken / Fikrimin İnce Gülü)
//  Kart: Arduino Uno
//  Sensor: HC-SR04 (TRIG D9, ECHO D10)
//  Buzzer: D3
// =====================

// ---- Pinler ----
#define TRIG_PIN 9
#define ECHO_PIN 10
#define BUZZER_PIN 3

// ---- Notalar ----
#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523

// ---- Mini piyano (1 oktav) ----
const int pianoNotes[] = { NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_A4, NOTE_B4, NOTE_C5 };
const int pianoCount = sizeof(pianoNotes) / sizeof(pianoNotes[0]);

// ---- Şarkı: Üsküdar’a Gider İken (kısa, buzzer için uygun) ----
const int melody[] = {
  NOTE_G4, NOTE_A4, NOTE_G4, NOTE_F4,
  NOTE_E4, NOTE_F4, NOTE_G4,
  NOTE_A4, NOTE_G4, NOTE_F4,
  NOTE_E4, NOTE_D4,
  NOTE_E4, NOTE_F4, NOTE_G4
};

const int durations[] = {
  400, 400, 400, 400,
  400, 400, 800,
  400, 400, 400,
  400, 800,
  400, 400, 800
};

const int melodyLen = sizeof(melody) / sizeof(melody[0]);

// Şarkının sürekli tekrar tetiklenmesini önlemek için kilit
bool songLock = false;

// ---- Mesafe okuma ----
long readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout
  if (duration == 0) return -1; // ölçüm yok / timeout

  long cm = (long)(duration * 0.034 / 2.0);
  return cm;
}

// ---- Şarkı çalma ----
void playSong() {
  for (int i = 0; i < melodyLen; i++) {
    tone(BUZZER_PIN, melody[i]);
    delay(durations[i]);
    noTone(BUZZER_PIN);
    delay(60);
  }
}

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Serial.begin(9600);
}

void loop() {
  long cm = readDistanceCm();

  Serial.print("Mesafe (cm): ");
  Serial.println(cm);

  if (cm < 0) { // ölçüm yoksa sessiz
    noTone(BUZZER_PIN);
    delay(50);
    return;
  }

  // =====================
  // 1) ŞARKI MODU (150–200 cm)
  // =====================
  if (cm >= 150 && cm <= 200) {
    if (!songLock) {
      songLock = true;     // aralıkta kaldıkça tekrar çalmasın
      playSong();
      noTone(BUZZER_PIN);
    }
    delay(50);
    return;
  } else {
    // aralıktan çıkınca yeniden tetiklenebilir
    songLock = false;
  }

  // =====================
  // 2) PİYANO MODU (5–45 cm)
  // =====================
  const int minCm = 5;
  const int maxCm = 45;

  if (cm < minCm || cm > maxCm) {
    noTone(BUZZER_PIN);
    delay(40);
    return;
  }

  // 5–45 cm aralığını 8 bölgeye ayır
  int zoneSize = (maxCm - minCm) / pianoCount; // 40/8=5
  if (zoneSize < 1) zoneSize = 1;

  int index = (cm - minCm) / zoneSize;
  if (index < 0) index = 0;
  if (index >= pianoCount) index = pianoCount - 1;

  tone(BUZZER_PIN, pianoNotes[index]);
  delay(60);
}
