# PoC fisik satu kanal gas

Tujuannya menguji apakah perubahan tegangan modul MQ135 dapat direkam, diulang, dan diamati sampai pulih. ESP32-S3 mengirim data ADS1115 ke laptop melalui USB. Halaman monitor bekerja lokal tanpa server, instalasi Python, atau akun tambahan. Tidak ada model klasifikasi di firmware ini.

## 1. Cek komponen sebelum memberi daya

Diasumsikan board pengembangan ESP32-S3 N16R8 dengan GPIO8 dan GPIO9 bebas, breakout ADS1115 dengan resistor pull-up SDA/SCL ke VDD, serta modul MQ135 dengan VCC, GND, AO dan DO. N16R8 hanya menunjukkan kapasitas memori. Cocokkan label pin fisik dengan skema board. Bila hanya ada modul ESP32 tanpa papan USB, perlu perangkat pemrogram dan catu yang sesuai.

Cabut USB setiap mengubah sambungan. Gunakan kabel data. Pin 5V/VBUS harus benar-benar menyediakan daya saat USB terhubung dan jalur dayanya harus mampu memasok board serta pemanas. Pemanas MQ135 saja hingga 950 mW, sekitar 190 mA pada 5 V. Pin VIN pada beberapa papan hanya masukan. Jika meragukan, pinjam multimeter dan cek skema serta tegangan berbeban sebelum menyambungkan AO. Jangan menyuntikkan catu kedua ke pin USB/5V board. Pemanas menjadi panas. Gunakan permukaan tahan panas, ventilasi baik dan pengawasan. Jauhkan cairan, pelarut, api, dan bahan mudah terbakar.

![Wiring lengkap ESP32-S3, MQ135 dan ADS1115](wiring-lengkap.png)

Pada gambar lengkap, baris 20 sisi A–E berfungsi sebagai ground bersama. A20 untuk GND ESP32, B20 untuk GND ADS1115, C20 untuk ADDR, D20 untuk kaki bawah R2, dan E20 untuk GND MQ135. Gunakan satu kabel per sambungan. Tidak perlu jumper ground tambahan. Ikuti label pin pada modul fisik.

| Dari | Ke |
|---|---|
| ESP32 3V3 | ADS1115 VDD atau VCC |
| ESP32 GND | Rel ground bersama |
| ADS1115 GND dan ADDR | Rel ground bersama (alamat 0x48) |
| ESP32 GPIO8 | ADS1115 SDA |
| ESP32 GPIO9 | ADS1115 SCL |
| Keluaran 5 V USB yang terverifikasi | MQ135 VCC |
| MQ135 GND | Rel ground bersama |
| MQ135 AO | Ujung atas R1 |
| Ujung bawah R1 | Satu baris bersama ADS1115 A0 dan ujung atas R2 |
| Ujung bawah R2 | Rel ground bersama |

Biarkan MQ135 DO, ADS1115 ALRT dan A1–A3 kosong. Bila breakout tidak punya pull-up, tambahkan satu 4,7 kΩ dari SDA ke 3V3 dan satu dari SCL ke 3V3. Jangan tarik ke 5 V.

```
MQ135 AO ─── R1 1 kΩ ───●──── ADS1115 A0
                          │
                       R2 1 kΩ
                          │
GND bersama ──────────────┘
```

![Posisi jumper dan resistor](wiring.png)

Dua resistor 1 kOhm memberi beban total 2 kOhm pada AO. Tegangan AO dapat berubah akibat beban ini. Pakai pasangan yang sama untuk seluruh percobaan dan ukur ulang kondisi dasar setelah mengganti resistor.

Contoh pada satu sisi breadboard standar dengan kolom A–E yang terhubung per baris. AO ke A10, R1 dari B1 ke B15, jumper A0 ke C15, R2 dari D15 ke D20, E20 ke GND MQ135. Pastikan B15, C15, D15 tersambung. Cek rel yang putus di tengah. Jangan pasang kedua kaki satu resistor pada baris yang sama.

A0 = AO × R2/(R1 + R2). Dua resistor sama besar membagi dua, sehingga 5 V menjadi 2,5 V. Gunakan dua 1 kΩ, idealnya toleransi 1%. Bila berbeda, periksa kembali tegangan terburuk termasuk toleransi, lalu ubah R_TOP dan R_BOTTOM dalam ohm di sketch. Jangan sambungkan AO langsung ke A0 atau GPIO. Rentang ADC ±4,096 V tidak mengubah batas masukan terhadap catu 3,3 V. Pembagi ikut membebani keluaran modul. Estimasi AO hanya berlaku saat pembagi terpasang.

## 2. Arduino IDE di Windows

1. Unduh ZIP dari tombol Code di GitHub, ekstrak, lalu instal [Arduino IDE](https://www.arduino.cc/en/software/).
2. File → Preferences → Additional Boards Manager URLs. Tambahkan https://espressif.github.io/arduino-esp32/package_esp32_index.json .
3. Boards Manager → cari esp32 → instal **esp32 by Espressif Systems 4.0.0**. Wire sudah tersedia.
4. Buka MQ135_PoC/MQ135_PoC.ino. Pilih Tools → Board → ESP32S3 Dev Module. Flash Size 16MB, PSRAM OPI PSRAM untuk N16R8. Pengaturan partisi bawaan cukup untuk sketch ini.
5. Untuk percobaan pertama pasang ADS1115 saja, hubungkan A0 ke GND tanpa MQ135. Gunakan port USB bertanda UART/COM dan USB CDC On Boot Disabled. Jika memakai port USB native, gunakan USB Mode Hardware CDC and JTAG dan USB CDC On Boot Enabled. Pilih COM yang muncul saat kabel masuk.
6. Klik Verify lalu Upload. Bila berhenti di Connecting, tahan BOOT, tekan dan lepas RESET/EN, lepas BOOT, cek lagi COM dan ulangi Upload. Setelah upload tekan RESET bila perlu.
7. Buka Serial Monitor 115200 baud. Saat A0 ke GND, PANTAU harus mendekati nol. Jangan mulai siklus saat ini. Untuk cek pembagi, cabut USB, lepas jumper A0 ke GND dan pasang pembagi dengan masukan R1 ke 3V3 tanpa MQ135. Nyalakan kembali. A0 sekitar 1,65 V untuk dua resistor sama. Ini cek sambungan, bukan kalibrasi.
8. Cabut USB, lepaskan 3V3 dari masukan R1, pasang MQ135 sesuai tabel. ADS1115 tetap dicatu 3V3. Periksa lagi lalu sambungkan USB. Bila ada multimeter, bandingkan AO dan A0 saat berbeban. Angka A0 semestinya sekitar setengah AO.

## 3. Jalankan percobaan

- Tutup Serial Monitor dan Serial Plotter. Buka monitor.html hasil ekstraksi di Edge atau Chrome desktop, klik Hubungkan USB dan pilih COM. Saat port dibuka, board bisa memulai ulang. Tunggu PANTAU. Alternatif tanpa browser, kirim huruf s di Serial Monitor untuk mulai atau x untuk batal. Hanya satu aplikasi boleh membuka port.
- Winsen mencantumkan pemanasan lebih dari 48 jam pada kondisi pengujian standar. Pisahkan uji sambungan awal dari data setelah pengondisian. Catat lama sensor menyala tiap sesi. Jangan meninggalkan breadboard panas tanpa pengawasan. Setelah dinyalakan kembali, amati pergeseran tegangan sampai stabil. Fase dasar 60 detik tidak menggantikan pengondisian.
- Siapkan dua wadah identik, satu kosong dan satu berisi biji kopi kering suhu ruang. Jaga jarak dan posisi tetap dengan penanda di meja. Hindari kontak langsung dengan sensor. Catat jarak, jumlah bahan, waktu, ventilasi, dan kejadian selama pengukuran. Respons terhadap kopi belum tentu terdeteksi.
- Beri nama kosong-01, klik Mulai siklus. Pada detik 0–59, biarkan udara sekitar. Saat PAPAR (60–159), dekatkan wadah kosong. Saat PULIH (160–309), jauhkan wadah. Tunggu SELESAI, simpan CSV dan PNG. Ganti nama menjadi kopi-01 dan ulangi dengan kopi. Ikuti hitung mundur agar waktu pemindahan konsisten.
- Lakukan lima ulangan per kondisi dengan urutan bergantian atau diacak. Tunggu tegangan kembali stabil sebelum percobaan berikutnya. Catat jika pemulihan lebih lama dari 150 detik. Jangan menghapus percobaan yang hasilnya kecil atau berlawanan arah. Simpan berkas sebelum siklus baru atau menutup halaman.
- Jika tidak ada perbedaan jelas, laporkan bahwa konfigurasi ini belum membedakan kedua kondisi. Cek variasi aliran udara, kelembapan, posisi dan pergeseran dasar. Tidak perlu menambah sumber gas berbahaya.

## 4. Membaca bukti

Setiap siklus lengkap menghasilkan 310 baris pada 1 Hz. Kolom ms dihitung sejak boot, detik sejak awal siklus. raw adalah hitungan ADC bertanda. A0_V = raw × 0,000125 V. AO_estimasi_V memperhitungkan rasio pembagi. delta_persen kosong pada fase dasar, lalu dihitung sebagai 100 × (A0 / rata-rata dasar − 1). Grafik memakai skala otomatis, jadi bandingkan nilai numerik antarpercobaan.

Monitor menghitung CV dasar (simpangan baku populasi dibagi rerata), puncak dengan magnitudo terbesar beserta tanda, luas trapesium bertanda dari 100 titik (99 interval), rerata 10 titik akhir paparan, kemiringan antara detik paparan 5 dan 20, serta waktu pertama mencapai 90% puncak searah. Sisa akhir adalah nilai mutlak rerata perubahan 10 titik terakhir pemulihan. t90 pada respons kecil dapat didominasi derau.

Bandingkan lima puncak kondisi kosong dengan lima puncak kopi, rentang keduanya, arah respons dan sisa akhir tiap siklus. CV dasar dalam satu siklus berbeda dari CV antarsiklus. Untuk puncak yang konsisten searah dan jauh dari nol, CV antarsiklus = 100 × simpangan baku sampel / nilai mutlak rerata. Jika rerata dekat nol, laporkan rentang dan simpangan baku. Bawa foto rangkaian, catatan kondisi, CSV, grafik dan tabel ulangan ke bimbingan.

Ini demonstrasi sebagian F1 dan pengolahan sinyal F3. Respons tegangan berbeda dari respons resistansi B300. Hasil belum membuktikan pemenuhan B200, kadar gas, ALT, klasifikasi susu, kinerja empat kanal, atau waktu siklus alat lengkap.

## Kendala umum

- ERROR ADS1115 0x48. Periksa SDA, SCL, ADDR, GND, catu 3V3, pull-up dan tipe ADC.
- ERROR A0. Putuskan daya dan periksa pembagi. Pemeriksaan perangkat lunak tidak melindungi masukan dari tegangan berlebih.
- Reset berulang saat MQ135 masuk. Lepaskan sensor dan cek kapasitas jalur 5 V serta kabel dengan multimeter.
- Grafik tidak bergerak. Tutup aplikasi serial lain, cek port dan pengaturan CDC, lalu buka ulang halaman.
- Rekaman parsial. Simpan terpisah, cari gangguan USB dan ulangi. Monitor memeriksa jumlah, urutan, fase, dan interval 1 detik dengan toleransi 250 ms sebagai pemeriksaan rekaman demo.

## Acuan

[Winsen MQ135](https://www.winsen-sensor.com/sensors/voc-sensor/mq135.html) • [TI ADS1115](https://www.ti.com/lit/ds/symlink/ads1115.pdf) • [Espressif DevKitC-1](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) • [Instalasi Arduino ESP32](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)


## PoC tanpa ADS1115

Buka MQ135_ADC_Internal/MQ135_ADC_Internal.ino. Gunakan ESP32S3 Dev Module dan Arduino-ESP32 4.0.0. Lepas ADS1115 dan semua kabelnya. Gunakan pembagi 1 kOhm + 1 kOhm sesuai gambar pembagi. Hubungkan C15 ke GPIO4, E20 ke GND ESP32, A10 ke AO MQ135, serta GND dan VCC MQ135 ke GND bersama dan keluaran 5 V yang sudah diverifikasi. Pertahankan satu kabel USB dan cabut sebelum merangkai.

Untuk tes awal dengan sensor dilepas, pakai masukan R1 ke 3V3. Pantauan GPIO4 seharusnya sekitar 1,65 V. Cabut USB dan lepaskan jumper uji sebelum memasang AO. File monitor.html tetap bisa dipakai. Tulisan A0 di monitor berarti tegangan pada GPIO4 untuk sketch ini dan kolom raw dibiarkan kosong. Tegangan dihitung dari rerata 16 pembacaan terkalibrasi oleh Arduino pada tiap detik. Gunakan hasil sebagai bukti respons satu sensor dengan ADC internal.
