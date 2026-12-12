/*
 * pt06_line_follower_state - Line follower 3 sensor, state machine non-blocking + memori arah terakhir
 * Pertemuan : 6 (Integrasi Sensor dan Aktuator, bagian 1)   Sub-CPMK: CPMK06-03-05, CPMK04-01-01
 * Papan     : Arduino Uno R3
 * Komponen  : 3 modul IR TCRT5000, driver L298N, 2 motor DC gearbox, baterai 2x18650 (7,4 V),
 *             chassis 2WD
 * Wiring    : sama dengan pt06_line_follower_3sensor
 *             IR kiri/tengah/kanan -> A0/A1/A2 ; ENA D5, IN1 D4, IN2 D7 ; ENB D6, IN3 D8, IN4 D12
 * Cara uji  : 1) Tentukan AMBANG dan polaritas dengan pt06_uji_sensor_ir
 *             2) Uji di lintasan dengan tikungan tajam. Robot yang kehilangan garis akan
 *                berputar ke arah terakhir garis terlihat (memori arah), dan berhenti jika
 *                garis tidak ditemukan dalam BATAS_CARI_MS.
 * Perbedaan : tanpa delay(); setiap keadaan (state) mengatur motor satu kali saat masuk,
 *             periode kontrol tetap PERIODE_KONTROL_MS.
 */

// ---- Blok motor standar (L298N, 2 motor DC) ----
const uint8_t PIN_ENA = 5, PIN_IN1 = 4, PIN_IN2 = 7;   // motor kiri
const uint8_t PIN_ENB = 6, PIN_IN3 = 8, PIN_IN4 = 12;  // motor kanan

void motorInit();                    // pinMode semua pin motor lalu berhenti()
void setMotor(int kiri, int kanan);  // -255..255 (di-constrain); positif = maju, negatif = mundur, 0 = berhenti
void maju(int kec);                  // kiri = kanan = +kec
void mundur(int kec);                // kiri = kanan = -kec
void belokKiri(int kec);             // kiri 0, kanan +kec (poros satu roda)
void belokKanan(int kec);            // kiri +kec, kanan 0
void putarKiri(int kec);             // kiri -kec, kanan +kec (putar di tempat)
void putarKanan(int kec);            // kiri +kec, kanan -kec
void berhenti();                     // kedua motor 0

void motorInit() {
  pinMode(PIN_ENA, OUTPUT);
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_ENB, OUTPUT);
  pinMode(PIN_IN3, OUTPUT);
  pinMode(PIN_IN4, OUTPUT);
  berhenti();
}

void setMotor(int kiri, int kanan) {
  kiri = constrain(kiri, -255, 255);
  kanan = constrain(kanan, -255, 255);
  // motor kiri: maju = IN1 HIGH & IN2 LOW
  digitalWrite(PIN_IN1, kiri > 0 ? HIGH : LOW);
  digitalWrite(PIN_IN2, kiri < 0 ? HIGH : LOW);
  analogWrite(PIN_ENA, abs(kiri));
  // motor kanan: maju = IN3 HIGH & IN4 LOW
  digitalWrite(PIN_IN3, kanan > 0 ? HIGH : LOW);
  digitalWrite(PIN_IN4, kanan < 0 ? HIGH : LOW);
  analogWrite(PIN_ENB, abs(kanan));
}

void maju(int kec)       { setMotor(kec, kec); }
void mundur(int kec)     { setMotor(-kec, -kec); }
void belokKiri(int kec)  { setMotor(0, kec); }
void belokKanan(int kec) { setMotor(kec, 0); }
void putarKiri(int kec)  { setMotor(-kec, kec); }
void putarKanan(int kec) { setMotor(kec, -kec); }
void berhenti()          { setMotor(0, 0); }
// ---- akhir blok motor standar ----

// ---- Konfigurasi sensor (ISI SETELAH menjalankan pt06_uji_sensor_ir) ----
const uint8_t PIN_IR[3] = {A0, A1, A2};            // kiri, tengah, kanan
const int AMBANG[3] = {512, 512, 512};             // ambang per sensor (0..1023)
const bool GARIS_NILAI_TINGGI = true;              // true: garis hitam => nilai > ambang

// ---- Konfigurasi kecepatan & waktu ----
const int KEC_LURUS = 150;
const int KEC_HALUS_DALAM = 70;
const int KEC_HALUS_LUAR = 150;
const int KEC_BELOK = 170;
const int KEC_PELAN = 100;
const int KEC_CARI = 130;                          // putar di tempat saat mencari garis
const unsigned long TUNDA_MULAI_MS = 3000;
const unsigned long PERIODE_KONTROL_MS = 5;        // seberapa sering sensor dibaca
const unsigned long BATAS_CARI_MS = 2500;          // lewat dari ini -> berhenti
const unsigned long PERIODE_DEBUG_MS = 250;

// ---- State machine ----
enum Keadaan : uint8_t {
  MENUNGGU,
  LURUS,
  KIRI_HALUS,
  KIRI_TAJAM,
  KANAN_HALUS,
  KANAN_TAJAM,
  PELAN,
  CARI_KIRI,    // garis hilang, garis terakhir terlihat di kiri
  CARI_KANAN,   // garis hilang, garis terakhir terlihat di kanan
  BERHENTI
};
void ganti(Keadaan baru);   // prototipe ditulis sendiri: wajib karena parameternya bertipe enum Keadaan

const char *NAMA_KEADAAN[] = {
  "MENUNGGU", "LURUS", "KIRI_HALUS", "KIRI_TAJAM", "KANAN_HALUS",
  "KANAN_TAJAM", "PELAN", "CARI_KIRI", "CARI_KANAN", "BERHENTI"
};

Keadaan keadaan = MENUNGGU;
int8_t arahTerakhir = 1;                 // -1 = garis terakhir di kiri, +1 = di kanan
unsigned long tMasuk = 0;                // kapan masuk ke keadaan sekarang
unsigned long tKontrol = 0;
unsigned long tDebug = 0;

bool diGaris(uint8_t i) {
  int v = analogRead(PIN_IR[i]);
  return GARIS_NILAI_TINGGI ? (v > AMBANG[i]) : (v < AMBANG[i]);
}

// Pindah keadaan: motor diatur SATU KALI di sini (aksi saat masuk)
void ganti(Keadaan baru) {
  if (baru == keadaan) return;
  keadaan = baru;
  tMasuk = millis();
  switch (baru) {
    case LURUS:       maju(KEC_LURUS); break;
    case KIRI_HALUS:  setMotor(KEC_HALUS_DALAM, KEC_HALUS_LUAR); break;
    case KIRI_TAJAM:  belokKiri(KEC_BELOK); break;
    case KANAN_HALUS: setMotor(KEC_HALUS_LUAR, KEC_HALUS_DALAM); break;
    case KANAN_TAJAM: belokKanan(KEC_BELOK); break;
    case PELAN:       maju(KEC_PELAN); break;
    case CARI_KIRI:   putarKiri(KEC_CARI); break;
    case CARI_KANAN:  putarKanan(KEC_CARI); break;
    default:          berhenti(); break;       // MENUNGGU, BERHENTI
  }
  digitalWrite(LED_BUILTIN, (baru == CARI_KIRI || baru == CARI_KANAN || baru == BERHENTI) ? HIGH : LOW);
  Serial.print(F("-> "));
  Serial.println(NAMA_KEADAAN[baru]);
}

void setup() {
  Serial.begin(9600);
  pinMode(LED_BUILTIN, OUTPUT);
  motorInit();
  tMasuk = millis();
  Serial.println(F("Line follower state machine - mulai dalam 3 detik"));
}

void loop() {
  unsigned long sekarang = millis();

  if (keadaan == MENUNGGU) {                       // jeda aman awal
    if (sekarang - tMasuk >= TUNDA_MULAI_MS) ganti(PELAN);
    return;
  }
  if (keadaan == BERHENTI) return;                 // macet: tetap berhenti sampai reset

  if (sekarang - tKontrol < PERIODE_KONTROL_MS) return;   // periode kontrol tetap
  tKontrol = sekarang;

  bool kiri = diGaris(0);
  bool tengah = diGaris(1);
  bool kanan = diGaris(2);

  if (!kiri && !tengah && !kanan) {                // 000: garis hilang
    if (keadaan == CARI_KIRI || keadaan == CARI_KANAN) {
      if (sekarang - tMasuk > BATAS_CARI_MS) ganti(BERHENTI);   // menyerah
    } else {
      ganti(arahTerakhir < 0 ? CARI_KIRI : CARI_KANAN);          // cari ke arah terakhir
    }
  } else {
    // garis terlihat: perbarui memori arah, lalu pilih keadaan
    if (kiri && !kanan) arahTerakhir = -1;
    if (kanan && !kiri) arahTerakhir = 1;

    if (!kiri && tengah && !kanan)      ganti(LURUS);
    else if (kiri && tengah && !kanan)  ganti(KIRI_HALUS);
    else if (kiri && !tengah && !kanan) ganti(KIRI_TAJAM);
    else if (!kiri && tengah && kanan)  ganti(KANAN_HALUS);
    else if (!kiri && !tengah && kanan) ganti(KANAN_TAJAM);
    else                                ganti(PELAN);       // 111 / 101
  }

  if (sekarang - tDebug >= PERIODE_DEBUG_MS) {
    tDebug = sekarang;
    Serial.print(kiri);
    Serial.print(tengah);
    Serial.print(kanan);
    Serial.print(F(" "));
    Serial.println(NAMA_KEADAAN[keadaan]);
  }
}
