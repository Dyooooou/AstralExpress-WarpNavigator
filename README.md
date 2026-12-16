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
| A | Buka atau tutup Numerical Analysis dari perencanaan dan laporan penerbangan |
| G | Aktifkan atau matikan tarikan planet saat merencanakan perjalanan |
| Tab | Tukar Euler eksplisit dan Runge–Kutta orde 4 |
| Kiri / Kanan | Geser pilihan langkah waktu h antara 1, 0,5, 0,25, 0,125 dan 0,05 detik |
| Bawah / Atas | Kurangi atau tambah kecepatan awal ke atas (Lift) sebesar 5 px/s |
| Spasi | Luncurkan kereta atau kembali dari laporan |
| R | Kembali ke perencanaan dengan parameter saat ini |
| Esc | Keluar |

Panel bawah juga bisa diklik. Garis penuh mengikuti hasil numerik. Titik emas menunjukkan lintasan acuan. Saat planet aktif, titik abu-abu menunjukkan lintasan analitik tanpa planet. Warna jingga menandakan jalur berisiko, hijau menandakan jalur aman.

## Numerical Analysis

Tekan **A** atau klik **Analysis**. Panel menghitung ulang kedua metode dengan Lift dan gravitasi yang sama seperti misi saat ini. Pilihan di panel tidak mengubah rencana penerbangan.

![Grafik konvergensi, perbandingan solver dan tabel iterasi](docs/analysis.png)

- **Grafik** menampilkan galat absolut posisi vertikal di portal pada skala logaritmik untuk kedua sumbu. Dari kiri ke kanan, h mengecil dari 1 ke 0,05 detik. Kuning menunjukkan Euler dan hijau menunjukkan RK4. Pilih titik dengan mouse atau panah kiri dan kanan.
- **Perbandingan** menampilkan galat terhadap acuan, posisi Y di portal, durasi penerbangan simulasi, jumlah langkah, jumlah evaluasi fungsi turunan, dan waktu komputasi untuk h yang dipilih.
- **Tabel iterasi** dimulai pada kondisi awal n = 0. Kolom dt menunjukkan durasi langkah aktual, termasuk langkah terakhir yang bisa lebih pendek saat mencapai portal. Tekan Tab atau klik metode untuk mengganti tabel. Gunakan roda mouse, panah atas dan bawah, atau tombol halaman. Home dan End menuju halaman pertama dan terakhir.

### Membaca biaya komputasi

Euler mengevaluasi fungsi turunan satu kali per langkah, RK4 empat kali. Jika satu langkah melewati portal, solver juga menghitung 40 percobaan bagi dua dan satu langkah ulang hingga titik potong. Contohnya, pada Lift 160 px/s, planet aktif dan h = 1 s, masing-masing metode menyimpan 4 langkah. Total evaluasinya 45 untuk Euler dan 180 untuk RK4.

Kolom **Mean time (us)** menunjukkan rata-rata waktu per simulasi dalam mikrodetik dari 256 pengulangan setiap kali panel dibuka. Pengukuran mencakup integrasi dan pencarian portal, serta mengecualikan penghitungan acuan dan rendering. Waktu bergantung pada perangkat dan beban sistem. Jumlah evaluasi fungsi dapat dibandingkan antarperangkat.

## Demo gravitasi planet

1. Tekan Spasi dengan konfigurasi awal Euler, h = 1 s, Lift = 160 px/s. Kereta menabrak cincin atas.
2. Tekan R lalu Tab dan Spasi. RK4 membawa kereta melewati portal dengan langkah dan kecepatan awal yang sama.
3. Pilih RK4 dengan h = 0,05 s dan Lift = 150 px/s. Tekan G untuk membandingkan lintasan. Tanpa planet, kereta lolos. Saat planet aktif, kereta tertarik ke bawah dan menabrak cincin bawah.
4. Saat planet aktif, naikkan Lift menjadi 160 px/s untuk kembali masuk portal. Rentang Lift saat planet aktif adalah 130–180 px/s agar jalur tetap terlihat. Tanpa planet, rentangnya 100–180 px/s. Mengaktifkan planet menaikkan nilai di bawah 130 ke batas tersebut.

![Kereta melintas di atas planet](docs/gravity.png)

![Tabrakan dan pecahan kereta](docs/collision.png)

## Model numerik

Sumbu y positif ke bawah. Titik depan kereta berangkat dari (320, 425) px dengan kecepatan awal (180, -Lift) px/s. Planet jingga di (680, 435) menarik kereta pada kedua sumbu. Planet biru hanya hiasan. Model memakai satuan permainan dengan gravitasi latar dan hambatan vertikal yang sama seperti versi awal.

```text
dx = 680 - x
dy = 435 - y
k = mu / (dx^2 + dy^2 + 35^2)^(3/2)
x' = vx                 vx' = k dx
y' = vy                 vy' = 60 - 0.15 vy + k dy
```

Parameter mu bernilai 900000 px³/s² saat planet aktif dan nol saat nonaktif. Pelunakan sejauh 35 px membatasi percepatan di dekat pusat planet. Hanya portal yang memiliki deteksi tabrakan.

Euler eksplisit dan RK4 mengintegrasikan keempat komponen di `flight.c`. Saat sebuah langkah melewati x = 1040 px, metode bagi dua mencari durasi langkah terakhir agar kereta tiba di bidang portal. Animasi memakai interpolasi linear antarhasil langkah sehingga FPS tidak menentukan hasil akhir.

- **Abs. error** mengukur selisih mutlak posisi y di bidang portal terhadap acuan. Saat planet aktif, acuannya RK4 dengan h = 0,0025 s. Setiap lintasan dinilai saat masing-masing mencapai portal. Tanpa planet, waktu tiba tepat 4 s dan solusi analitiknya adalah `y(t) = 425 + 400 t - (Lift + 400) (1 - exp(-0.15 t)) / 0.15`.
- **Gate offset** mengukur y numerik dikurangi pusat portal (340 px). Nilai negatif berarti terlalu tinggi.
- **Tabrakan** menggunakan setengah tinggi kereta 33 px pada bidang portal. Radius dalam 103 px dan luar 144 px. Offset absolut di bawah 70 px berarti lolos, 70 sampai 177 px berarti menyentuh cincin dan meledak, di atas 177 px berarti meleset. Model ini mengecek satu penampang saat ujung kereta tiba.

## Pengujian

```powershell
make test
.\navigator.exe --check
```

Tes pertama berjalan tanpa grafis dan memeriksa batas tabrakan, langkah Euler, hasil simulasi, interpolasi dan konvergensi. Tes kedua memerlukan konteks grafis Raylib. Tes menjalankan dua peluncuran dengan jendela tersembunyi, memeriksa kontrol, fase animasi serta navigasi panel analisis, dan menghasilkan sepuluh berkas `check-*.png`. Kode keluar 0 menandakan lulus.

Hasil uji saat planet aktif pada Lift = 160 px/s dengan y acuan sekitar 399,145669 px.

| Metode | h (s) | Waktu tiba (s) | y akhir (px) | Galat absolut (px) | Hasil |
|---|---:|---:|---:|---:|---|
| Euler | 1 | 3,792480 | 257,129565 | 142,016104 | Tabrakan |
| Euler | 0,5 | 3,767590 | 322,767138 | 76,378531 | Lolos |
| RK4 | 1 | 3,778202 | 398,777367 | 0,368301 | Lolos |
| RK4 | 0,05 | 3,780475 | 399,145672 | 0,000003 | Lolos |

Hasil uji tanpa planet pada Lift = 160 px/s dengan y analitik sekitar 340,563441 px.

| Metode | h (s) | y akhir (px) | Galat absolut (px) | Hasil |
|---|---:|---:|---:|---|
| Euler | 1 | 240,490000 | 100,073441 | Tabrakan |
| Euler | 0,5 | 292,590835 | 47,972607 | Lolos |
| RK4 | 1 | 340,569319 | 0,005878 | Lolos |
| RK4 | 0,5 | 340,563787 | 0,000345 | Lolos |

## Asal kode

Geometri kereta, planet, portal, dan terowongan dalam `art.h` diadaptasi dari [Warp Jump versi 3](https://github.com/Dyooooou/AstralExpressAnimationWithRaylib) tugas Grafika Komputer. `main.c` mengelola input, visualisasi dan animasi. `flight.h` dan `flight.c` memuat model gerak dan solver yang diuji terpisah di `test_flight.c`. Berkas executable dan keluaran tes grafis diabaikan Git.
