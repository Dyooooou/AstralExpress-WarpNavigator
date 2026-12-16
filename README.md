# Astral Express — Warp Navigator

Prototipe game Komputasi Numerik dengan C99 dan Raylib. Misi pertama menguji pengaruh metode integrasi dan ukuran langkah terhadap keberhasilan kereta melewati portal.

![Perencanaan lintasan](docs/planning.png)

## Main di Windows

Buka `navigator.exe` hasil kompilasi. Untuk membangun ulang dari kode sumber, gunakan GCC, Make dan Raylib 5.5. Pastikan header dan pustaka Raylib bisa ditemukan GCC. Dari direktori proyek jalankan perintah berikut di PowerShell.

```powershell
make
.\navigator.exe
```

| Kontrol | Fungsi |
|---|---|
| Tab | Tukar Euler eksplisit dan Runge–Kutta orde 4 |
| Kiri / Kanan | Geser pilihan langkah waktu h antara 1, 0,5, 0,25, 0,125 dan 0,05 detik |
| Bawah / Atas | Kurangi atau tambah kecepatan awal ke atas (Lift) sebesar 5 px/s |
| Spasi | Luncurkan kereta atau kembali dari laporan |
| R | Kembali ke perencanaan dengan parameter saat ini |
| Esc | Keluar |

Panel bawah juga bisa diklik. Garis penuh mengikuti hasil numerik. Titik emas menunjukkan solusi analitik. Warna jingga menandakan jalur berisiko, hijau menandakan jalur aman.

## Demo dua percobaan

1. Tekan Spasi dengan konfigurasi awal Euler, h = 1 s, Lift = 160 px/s. Kereta menabrak cincin atas.
2. Tekan R lalu Tab dan Spasi. RK4 membawa kereta melewati portal dengan langkah dan kecepatan awal yang sama.
3. Untuk percobaan lanjutan, coba Euler dengan h = 0,5 s. Uji juga RK4 dengan Lift = 120 px/s agar terlihat bahwa akurasi tinggi tetap memerlukan arah peluncuran yang sesuai.

![Tabrakan dan pecahan kereta](docs/collision.png)

## Model numerik

Sumbu y positif ke bawah. Titik depan kereta berangkat dari (320, 425) px. Kecepatan horizontal tetap 180 px/s sehingga bidang portal x = 1040 px tercapai tepat pada t = 4 s. Gerak vertikal memakai gravitasi seragam dan hambatan linear. Planet hanya bagian dari latar.

```text
x(t) = 320 + 180 t
y' = v
v' = 60 - 0.15 v
v(0) = -Lift
y_exact(t) = 425 + 400 t - (Lift + 400) (1 - exp(-0.15 t)) / 0.15
```

`flight.c` mengintegrasikan pasangan (y, v) dengan langkah tetap. Semua pilihan h membagi waktu tempuh secara bulat. Animasi menggunakan interpolasi linear antarhasil langkah sehingga FPS tidak menentukan hasil akhir.

- **Abs. error** mengukur nilai absolut selisih y numerik dan y analitik pada t = 4 s.
- **Gate offset** mengukur y numerik dikurangi pusat portal (340 px). Nilai negatif berarti terlalu tinggi.
- **Tabrakan** menggunakan setengah tinggi kereta 33 px pada bidang portal. Radius dalam 103 px dan luar 144 px. Offset absolut di bawah 70 px berarti lolos, 70 sampai 177 px berarti menyentuh cincin dan meledak, di atas 177 px berarti meleset. Model ini mengecek satu penampang saat ujung kereta tiba.

## Pengujian

```powershell
make test
.\navigator.exe --check
```

Tes pertama berjalan tanpa grafis dan memeriksa batas tabrakan, langkah Euler, hasil simulasi, interpolasi dan konvergensi. Tes kedua memerlukan konteks grafis Raylib. Tes menjalankan dua peluncuran dengan jendela tersembunyi, memeriksa kontrol serta fase animasi, dan menghasilkan lima berkas `check-*.png`. Kode keluar 0 menandakan lulus.

Hasil uji pada Lift = 160 px/s dengan y analitik sekitar 340,563441 px.

| Metode | h (s) | y akhir (px) | Galat absolut (px) | Hasil |
|---|---:|---:|---:|---|
| Euler | 1 | 240,490000 | 100,073441 | Tabrakan |
| Euler | 0,5 | 292,590835 | 47,972607 | Lolos |
| RK4 | 1 | 340,569319 | 0,005878 | Lolos |
| RK4 | 0,5 | 340,563787 | 0,000345 | Lolos |

## Asal kode

Geometri kereta, planet, portal, dan terowongan dalam `art.h` diadaptasi dari [Warp Jump versi 3](https://github.com/Dyooooou/AstralExpressAnimationWithRaylib) tugas Grafika Komputer. `main.c` mengelola input, visualisasi dan animasi. `flight.h` dan `flight.c` memuat model gerak dan solver yang diuji terpisah di `test_flight.c`. Berkas executable dan keluaran tes grafis diabaikan Git.
