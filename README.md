# Robot Line Follower 3-Sensor Berbasis Arduino Uno

Purwarupa robot bergerak otonom (*line follower*) yang dirancang untuk mendeteksi dan mengikuti lintasan garis secara stabil menggunakan mikrokontroler Arduino Uno R3, tiga sensor inframerah (IR) 3-pin, dan driver motor L298N. Logika kendali menggunakan arsitektur *non-blocking state machine* (`pt06_line_follower_state.ino`) sehingga pembacaan sensor dan pengaturan kecepatan motor berjalan responsif tanpa terhambat fungsi `delay()`.

## Daftar Komponen

| No | Komponen | Jumlah | Keterangan |
| :--- | :--- | :---: | :--- |
| 1 | Arduino Uno R3 | 1 | Mikrokontroler utama |
| 2 | Modul Sensor IR 3-Pin (`OUT`, `VCC`, `GND`) | 3 | Deteksi garis (kiri, tengah, kanan) |
| 3 | Driver Motor L298N | 1 | Pengendali arah dan kecepatan (PWM) motor DC |
| 4 | Motor DC Gearbox + Roda | 2 | Penggerak sasis 2WD |
| 5 | Sasis Robot 2WD | 1 | Rangka utama robot |
| 6 | Baterai 18650 (2 seri, 7,4 V) + Holder | 1 set | Catu daya utama |
| 7 | Kabel Jumper | Secukupnya | Penghubung antar komponen |

## Pemetaan Pin (*Pin Mapping*)

### Sensor Inframerah (IR)
| Sensor | Pin Modul | Pin Arduino Uno |
| :--- | :---: | :---: |
| IR Kiri | `OUT` | `A0` |
| IR Tengah | `OUT` | `A1` |
| IR Kanan | `OUT` | `A2` |
| Semua Sensor | `VCC` / `GND` | `5V` / `GND` |

### Driver Motor L298N
| Sisi Motor | Pin L298N | Pin Arduino Uno | Fungsi |
| :--- | :---: | :---: | :--- |
| Motor Kiri | `ENA` | `D5` | Kecepatan (PWM) |
| Motor Kiri | `IN1` | `D4` | Kontrol arah 1 |
| Motor Kiri | `IN2` | `D7` | Kontrol arah 2 |
| Motor Kanan | `ENB` | `D6` | Kecepatan (PWM) |
| Motor Kanan | `IN3` | `D8` | Kontrol arah 1 |
| Motor Kanan | `IN4` | `D12` | Kontrol arah 2 |

> **Catatan Daya:** Pastikan pin `GND` dari baterai, L298N, dan Arduino Uno saling terhubung (*common ground*).

## Cara Menjalankan Program

1. Buka file `pt06_line_follower_state.ino` menggunakan **Arduino IDE**.
2. Pilih board **Arduino Uno** dan port COM yang sesuai.
3. Klik **Upload** untuk mengunggah program ke Arduino Uno R3.
4. Kalibrasi sensitivitas masing-masing sensor IR menggunakan potensiometer pada modul hingga LED indikator menyala/mati sesuai kontras warna garis lintasan.
5. Letakkan robot di atas lintasan dan nyalakan catu daya baterai 7,4 V.

## Keterbatasan Sistem

- Modul sensor IR 3-pin hanya menghasilkan keluaran digital (tinggi/rendah), sehingga pembacaan kurang halus dibanding sensor analog (`AO`) pada tikungan sangat tajam.
- Pembacaan sensor dipengaruhi intensitas cahaya ruangan dan pantulan permukaan lintasan.
- Penurunan tegangan baterai 2x18650 memengaruhi torsi dan kecepatan motor DC.
