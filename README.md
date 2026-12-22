# Astral Express — Warp Navigator

Prototipe game Komputasi Numerik dengan C99 dan Raylib. Misi pertama menguji pengaruh metode integrasi dan ukuran langkah terhadap keberhasilan kereta melewati portal.

![Menu pemilihan mode](docs/menu.png)

## Main di browser

[Mainkan Warp Navigator di GitHub Pages](https://dyooooou.github.io/AstralExpress-WarpNavigator/). Gunakan browser dengan WebGL dan WebAssembly, keyboard, serta mouse. Tekan 1–4 untuk memilih mode dan Esc untuk kembali ke menu. Tutup tab untuk keluar.

Versi web memakai kode C dan simulasi yang sama dengan versi desktop. Untuk membangun ulang di Windows, gunakan paket Raylib 5.5 dengan `libraylib.web.a`, contoh font Anonymous Pro, dan Emscripten 3.1.71. Jalankan dari direktori proyek di PowerShell.

```powershell
.\web\build.ps1 -RaylibRoot C:\raylib
python -m http.server 8724 --bind 127.0.0.1 --directory web/dist
```

Buka [pratinjau lokal](http://127.0.0.1:8724/). GitHub Pages menyajikan isi `web/dist` dari root cabang `gh-pages`. Setelah mengubah kode di `main`, bangun ulang dan perbarui cabang tersebut untuk menerbitkan versi baru.

## Main di Windows

Buka `warp-menu.exe` untuk versi empat mode. Build ini membiarkan `navigator.exe` lama tetap utuh. Untuk membangun ulang dari kode sumber, gunakan GCC, Make dan Raylib 5.5. Pastikan header dan pustaka Raylib bisa ditemukan GCC. Dari direktori proyek jalankan perintah berikut di PowerShell.

```powershell
make
.\warp-menu.exe
```

Klik mode atau gunakan panah atas/bawah dan Enter. Tombol 1 sampai 4 juga bisa langsung memilih mode. Esc kembali ke menu dan Esc dari menu keluar dari aplikasi. Classic menyimpan kondisi permainan selama aplikasi terbuka. Mode lainnya memulai ulang misi setiap kali dipilih.

Mode 2 sampai 4 memakai RK4 dengan langkah 1/120 detik dan tarikan planet aktif. Pertahankan ujung kereta di antara garis batas hingga mencapai portal dengan selisih vertikal kurang dari 70 px dari pusatnya. P atau Spasi menjeda dan melanjutkan penerbangan. R mengulang dari awal. Spasi dari laporan kembali ke persiapan.

### 2. Drag & Aim

Klik dan tahan badan kereta. Tarik ke kiri untuk menambah kecepatan mendatar dan ke bawah untuk menambah gaya angkat awal. Titik hijau memprediksi jalur aman, jingga menunjukkan risiko. Lepas untuk meluncur atau klik kanan untuk membatalkan. Coba tarik 100 piksel ke kiri dan 60 piksel ke bawah pada resolusi internal 1280 × 720. Hasilnya kecepatan awal (180, −160) px/s. Angka energi menunjukkan konsumsi saat ini dan perkiraan total dengan Simpson 1/3.

![Pratinjau tarikan kereta](docs/aim.png)

### 3. Real-time Thruster

Tekan Spasi lalu gunakan W/S untuk dorongan atas/bawah, A/D untuk mengerem atau mempercepat, dan Shift untuk boost ke depan. Coba tahan W sekitar 0,2 detik saat meluncur lalu lepaskan. Titik perjalanan memprediksi lintasan jika semua tombol dilepas sekarang. Cadangan manuver terpisah sebesar 30 kJ berkurang dengan daya 0,12 kali besar percepatan dorongan dalam satuan permainan. Saat habis, dorongan berhenti dan kereta tetap meluncur.

![Koreksi arah di tengah perjalanan](docs/thruster.png)

### 4. Interactive Planet

Arahkan kereta ke tengah portal dengan mengubah medan gravitasi sebelum peluncuran. Planet biru hanya dekorasi. Titik abu-abu menunjukkan lintasan analitik tanpa tarikan planet jingga. Kotak merah memperlihatkan posisi kereta saat diprediksi menyentuh planet.

![Prediksi jalur aman dengan planet di atas lintasan](docs/planet.png)

| Kontrol | Fungsi |
|---|---|
| Seret planet jingga | Atur pusat planet dalam rentang x 420–900 px dan y 165–460 px |
| Panah / Shift kiri + panah | Geser 5 px / 1 px |
| Roda mouse atau tombol − dan + | Ubah pengali gravitasi 0,25× sampai 2,00× per 0,25× |
| Spasi | Luncurkan dengan planet terkunci. Dari laporan, kembali menyunting konfigurasi terakhir |
| R | Pulihkan posisi (680, 435) px dan gravitasi 1,00× |

**Percobaan gravitasi.** Tempatkan planet di (680, 180) px. Gunakan kecepatan awal tetap (180, −135) px/s. Jalankan konfigurasi A, tekan Spasi dari laporan, lalu turunkan gravitasi dua tingkat untuk menjalankan B. Pengali hanya mengubah parameter μ planet. Ukuran planet, hambatan, dan gravitasi latar tetap sama.

| Percobaan | Gravitasi | Waktu simulasi | Hasil |
|---|---:|---:|---|
| A | 1,00× | 2,8750 s | Bagian belakang kereta menyentuh planet sebelum mencapai portal |
| B | 0,50× | 3,9213 s | Lolos pada y = 345,4375 px dengan konsumsi 74,3392 kJ |

Tarikan yang lebih lemah pada B memberi ruang bagi gerbong belakang. Program memeriksa kontak lingkaran planet berjari-jari 45 px dengan batas kereta 296 × 66 px setiap langkah. Ketika terjadi kontak, simulasi berhenti dan tidak memberikan angka selisih posisi di portal.

![Kontak gerbong belakang pada gravitasi 1,00 kali](docs/planet-contact.png)

![Laporan penerbangan pada gravitasi 0,50 kali](docs/planet-report.png)

### 1. Classic

![Perencanaan lintasan](docs/planning.png)

| Kontrol | Fungsi |
|---|---|
| A | Buka atau tutup Numerical Analysis dari perencanaan dan laporan penerbangan |
| T | Pilih Trapesium atau Simpson 1/3 untuk indikator energi saat perencanaan |
| E | Tukar tampilan Energy dan Solver di Numerical Analysis |
| G | Aktifkan atau matikan tarikan planet saat merencanakan perjalanan |
| Tab | Tukar Euler eksplisit dan Runge–Kutta orde 4 |
| Kiri / Kanan | Geser pilihan langkah waktu h antara 1, 0,5, 0,25, 0,125 dan 0,05 detik |
| Bawah / Atas | Kurangi atau tambah kecepatan awal ke atas (Lift) sebesar 5 px/s |
| Spasi | Luncurkan kereta atau kembali dari laporan |
| R | Kembali ke perencanaan dengan parameter saat ini |
| Esc | Tutup panel analisis atau kembali ke menu |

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

## Modul 8 — Konsumsi energi

Tekan **T** saat perencanaan untuk memilih metode pada indikator energi. Setiap percobaan dimulai dengan 100 kJ dan memakai Simpson 1/3 secara default saat game dibuka. Penghitungan berhenti di bidang portal. Laporan menampilkan energi yang dipakai dan sisanya. Energi menjadi ukuran efisiensi perjalanan, sedangkan hasil misi tetap mengikuti posisi kereta di portal.

Tekan **A** lalu **E** untuk membuka perbandingan energi. Gunakan **Tab** untuk beralih antara lintasan Euler dan RK4 serta **kiri / kanan** untuk mengganti h. Grafik memperlihatkan daya terhadap waktu. Luas di bawah kurva mewakili energi yang dikonsumsi. Tabel memuat daya di titik tengah dan akhir langkah serta energi kumulatif dari kedua metode. Baris nol menunjukkan keadaan awal.

![Grafik daya dan perbandingan integrasi numerik](docs/energy.png)

### Model dan integrasi

Model permainan menggunakan daya dasar 4 kW dan tambahan yang bergantung pada kecepatan dalam px/s. Koefisien dipilih untuk simulasi ini. Implementasi ada di [energy.c](energy.c).

```text
P(t) = 4 + 0.0004 (vx(t)^2 + vy(t)^2)      [kW]
E(T) = integral P(t) dt dari 0 sampai T    [kJ]
```

Setiap langkah berdurasi aktual dt dibagi menjadi dua subinterval sama panjang, termasuk langkah terakhir yang dipotong di portal. Kedua metode menggunakan daya awal P0, tengah Pm, dan akhir P1 yang sama. Dengan n langkah tersedia 2n + 1 sampel daya unik.

```text
Trapesium komposit    dE = dt (P0 + 2 Pm + P1) / 4
Simpson 1/3           dE = dt (P0 + 4 Pm + P1) / 6
```

Kecepatan diinterpolasi linear antarhasil solver sebelum menghitung daya. Karena itu, daya berbentuk kuadratik pada tiap langkah dan Simpson tepat untuk kurva interpolasi tersebut. Solusi gerak Euler atau RK4 tetap memiliki galat. **Absolute difference** mengukur selisih mutlak dua estimasi energi pada lintasan yang sama. Galat terhadap energi fisik yang sebenarnya tidak diketahui. Indikator selama animasi menghitung ulang sebagian langkah dari waktu simulasi sehingga hasil tidak bergantung pada FPS.

Hasil uji dengan RK4, Lift 160 px/s dan planet aktif.

| h (s) | Trapesium (kJ) | Simpson 1/3 (kJ) | Selisih (kJ) |
|---:|---:|---:|---:|
| 1 | 80,982800 | 80,631404 | 0,351396 |
| 0,5 | 81,008180 | 80,918297 | 0,089883 |
| 0,25 | 81,012645 | 80,989791 | 0,022854 |
| 0,125 | 81,013763 | 81,008046 | 0,005717 |
| 0,05 | 81,014107 | 81,013192 | 0,000916 |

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

Parameter mu dasar bernilai 900000 px³/s² saat planet aktif dan nol saat nonaktif. Pelunakan sejauh 35 px membatasi percepatan di dekat pusat planet. Mode Interactive Planet juga memeriksa tabrakan dengan planet.

Euler eksplisit dan RK4 mengintegrasikan keempat komponen di `flight.c`. Saat sebuah langkah melewati x = 1040 px, metode bagi dua mencari durasi langkah terakhir agar kereta tiba di bidang portal. Animasi memakai interpolasi linear antarhasil langkah sehingga FPS tidak menentukan hasil akhir.

- **Abs. error** mengukur selisih mutlak posisi y di bidang portal terhadap acuan. Saat planet aktif, acuannya RK4 dengan h = 0,0025 s. Setiap lintasan dinilai saat masing-masing mencapai portal. Tanpa planet, waktu tiba tepat 4 s dan solusi analitiknya adalah `y(t) = 425 + 400 t - (Lift + 400) (1 - exp(-0.15 t)) / 0.15`.
- **Gate offset** mengukur y numerik dikurangi pusat portal (340 px). Nilai negatif berarti terlalu tinggi.
- **Tabrakan** menggunakan setengah tinggi kereta 33 px pada bidang portal. Radius dalam 103 px dan luar 144 px. Offset absolut di bawah 70 px berarti lolos, 70 sampai 177 px berarti menyentuh cincin dan meledak, di atas 177 px berarti meleset. Model ini mengecek satu penampang saat ujung kereta tiba.

## Pengujian

```powershell
make test
.\warp-menu.exe --check
```

Tes pertama berjalan tanpa grafis dan memeriksa batas tabrakan, langkah Euler, hasil simulasi, interpolasi dan konvergensi. Pengujian energi mencakup daya konstan, polinom kubik, langkah terakhir yang lebih pendek, dan 280 konfigurasi penerbangan. Tes tambahan memeriksa 378 kombinasi kecepatan awal, koreksi arah dan habisnya cadangan.

Uji planet mencakup 30 posisi dengan 8 tingkat gravitasi. Dari 240 kasus, 180 menyentuh planet, 1 keluar koridor dan 59 mencapai bidang portal. Pada 59 kasus tersebut, selisih vertikal maksimum antara RK4 120 Hz dan RK4 480 Hz sebesar 2,41 × 10⁻⁸ px. Ini mengukur konsistensi terhadap ukuran langkah. Tes terpisah membandingkan kasus tanpa tarikan planet dengan solusi analitik.

Tes kedua menggunakan jendela Raylib tersembunyi dan menjalankan skenario keempat mode serta panel analisis. Tes ini menulis 25 berkas `check-*.png` di direktori kerja. Gunakan direktori terpisah untuk menyimpan hasil lama. Kode keluar 0 menandakan lulus.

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
