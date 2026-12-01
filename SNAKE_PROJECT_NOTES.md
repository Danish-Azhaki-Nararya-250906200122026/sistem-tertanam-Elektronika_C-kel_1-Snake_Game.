# Snake Arcade: Evolution — Catatan Proyek

Game dikembangkan dari kerangka `sw/game/game.c` pada RV32 Game Kit. Kode menggunakan HAL yang sama untuk versi laptop SDL2 dan FPGA Basys 3 (RISC-V RV32I).

## Fitur permainan

### Fitur wajib jobsheet

- Kontrol keyboard empat arah: tombol panah atau WASD.
- Gerakan disinkronkan dengan frame 60 FPS melalui `wait_vsync()`.
- Makanan biasa ditempatkan secara acak dengan `rand16()`.
- Ular bertambah panjang saat memakan makanan.
- Tabrakan badan sendiri terdeteksi.
- Skor ditampilkan pada VGA dan 7-segment melalui `score_show()`.
- Kondisi Game Over dan restart tanpa reset board.
- Badan ular dikelola sebagai ring buffer koordinat.

### Fitur pengembangan Snake Arcade: Evolution

1. **Main Menu** — menampilkan judul, high score, kontrol, dan pemilih mode.
2. **Pause** — tombol `P` menghentikan permainan sementara; `P` kembali melanjutkan dan `Esc` kembali ke menu.
3. **Level System** — level naik setiap 5 poin; kecepatan meningkat bertahap sampai level 6.
4. **Obstacle** — mode Challenge membuat 12 rintangan di arena. Menabrak rintangan mengakhiri permainan.
5. **Special Food** — setelah makanan biasa dimakan, ada peluang 1 dari 4 untuk memunculkan makanan spesial. Makanan spesial bertahan 5 detik, menambah 5 poin, dan membuat ular bertambah panjang.
6. **High Score** — skor terbaik dipertahankan selama program/board tetap menyala. Nilai ini disimpan di RAM, bukan memori permanen setelah daya dimatikan.
7. **Game Over** — menampilkan skor akhir dan rekor; `Enter`/`Space` untuk bermain lagi, `Esc` untuk kembali ke menu.
8. **Wrap Mode** — ular yang melewati sisi arena muncul dari sisi seberang. Tabrakan dengan badan sendiri tetap berlaku.

## Mode permainan

| Mode | Batas arena | Rintangan |
| --- | --- | --- |
| Classic | Menabrak batas menyebabkan Game Over | Tidak ada |
| Challenge | Menabrak batas menyebabkan Game Over | 12 rintangan tetap pada awal permainan |
| Wrap | Keluar dari satu sisi muncul di sisi seberang | Tidak ada |

Di Main Menu, gunakan tombol panah kiri/kanan atau `A`/`D` untuk memilih mode, lalu `Enter` atau `Space` untuk mulai.

## Kontrol

| Tombol | Fungsi |
| --- | --- |
| Panah / WASD | Menggerakkan ular |
| Enter / Space | Mulai permainan atau main lagi |
| P | Pause / lanjut |
| Esc | Kembali ke Main Menu dari permainan atau Game Over |
| F1 | Alihkan 7-segment antara skor dan Keyboard Input Monitor |
| Panah kiri/kanan atau A/D di menu | Memilih mode |

Tombol arah board Basys 3 dapat dipakai sebagai cadangan arah gerak; tombol tengah `btnC` berfungsi sebagai Enter/Space sesuai HAL kit. Pause dan navigasi mode memerlukan keyboard USB.

## Grid dan tampilan

- Framebuffer: 160 × 120 piksel.
- Ukuran sel: 4 × 4 piksel.
- Grid: 40 × 30 sel.
- Dua baris teratas digunakan untuk HUD.
- Warna menggunakan RGB332 satu byte per piksel.
- Arena dan layar penuh digambar ulang hanya saat berpindah state. Pada gameplay, posisi piksel ular diperbarui setiap frame untuk interpolasi; area posisi sebelumnya dipulihkan secara lokal, bukan menghapus seluruh framebuffer.

## Build dan pengujian

Jalankan perintah dari folder `rv32-game-kit`.

### Laptop

```bash
make pc APP=game
```

Di Windows gunakan terminal MSYS2 UCRT64 dengan GCC, Make, dan SDL2 terpasang. `F12` menyimpan tangkapan layar `screenshot.ppm`.

### FPGA Basys 3

```bash
make rv APP=game
```

Setelah build RISC-V berhasil, buka Vivado 2026.1 dan jalankan `hw/vivado/build_bitstream.tcl` atau Generate Bitstream. Program `release/rv32_game.bit` melalui Hardware Manager dan turunkan SW15 agar prosesor berjalan.

## Implementasi teknis

- Array ular dan rintangan bersifat statis; tidak memakai `malloc()`.
- Tidak memakai `printf()` atau pustaka standar C pada kode game.
- `wait_vsync()` menjaga loop utama pada frame 60 Hz.
- Posisi ular disimpan sebagai indeks sel, sehingga ring buffer lebih hemat memori.
- Level menentukan interval gerak: 8, 7, 6, 5, 4, lalu 3 frame per langkah.
- Special food berumur 300 frame (5 detik pada 60 FPS).
- High score bersifat volatile dan akan kembali nol setelah program/board kehilangan daya atau di-reset.

## Validasi yang dilakukan pada tahap pengembangan ini

- Pemeriksaan sintaks C host menggunakan GCC dengan `-Wall -Wextra -Werror` dan header stub SDL2/SDL2_ttf: lulus. Ini memeriksa sintaks/API yang dipakai, bukan link SDL runtime Windows.
- Pemeriksaan sintaks target `riscv32-unknown-elf`, `-march=rv32i -mabi=ilp32` menggunakan Clang: lulus.
- Build/link uji target RV32I menggunakan Clang + LLD dan linker script kit: lulus. Ukuran hasil pemeriksaan terakhir: `.text` 12.772 byte, `.data` 8 byte, `.bss` 2.544 byte (total 15.324 byte menurut `size`). Ini pemeriksaan awal, bukan pengganti build resmi xPack.
- Uji logika menggunakan HAL tiruan: lulus untuk pemilihan mode, rintangan Challenge, pause/resume, makanan biasa, makanan spesial dan timeout-nya, Wrap Mode, tabrakan dinding Classic, serta retensi high score saat restart.

Pengujian tersebut belum menggantikan pengujian visual SDL2 untuk versi fitur terbaru pada komputer pengguna, build resmi menggunakan xPack `riscv-none-elf-gcc`, sintesis Vivado, maupun pengujian fisik pada Basys 3.

## Pekerjaan proyek yang masih harus dilakukan

- Uji ulang semua fitur secara visual dengan `make pc APP=game` pada laptop.
- Build resmi menggunakan RISC-V GCC xPack dan uji `make rv APP=game`.
- Integrasi dan pengujian seluruh fitur pada Basys 3.
- Pilih dan kerjakan minimal satu tugas pengembangan hardware RISC-V sesuai jobsheet, lengkap dengan testbench.
- Ambil screenshot, video demo board, isi tabel pengamatan, jawaban pertanyaan, dan susun laporan akhir.


## Revisi V3: UI dan fullscreen PC

Berdasarkan video pengujian, kontrol dan alur mode V2 dipertahankan karena sudah berjalan lancar. Revisi visual V3 menambahkan fullscreen PC dengan F11/Alt+Enter, integer scaling pada framebuffer 160x120, kontras arena yang lebih lembut, serta tata letak menu/HUD/Pause/Game Over yang lebih teratur. Fullscreen merupakan fitur HAL PC dan tidak mengubah output VGA Basys 3.


## Catatan font V4

- Versi laptop: teks UI dirender dengan font TrueType sans-serif (Segoe UI, fallback Arial/Tahoma) melalui SDL2_ttf pada resolusi jendela, bukan diperbesar dari bitmap kecil.
- Versi FPGA: memakai glyph sans-serif raster 8 px di `sw/common/font_sans.h`. Karena framebuffer Basys 3 pada kit hanya 160x120 piksel RGB332, hasil fisik tetap berbasis piksel tetapi bentuk huruf lebih proporsional dan mudah dibaca.
- Paket tambahan Windows/MSYS2 UCRT64: `mingw-w64-ucrt-x86_64-SDL2_ttf`. Pasang dengan `pacman -S --needed mingw-w64-ucrt-x86_64-SDL2_ttf`.
- Perubahan V4 hanya menyentuh tipografi, pengukuran lebar teks, dan posisi teks agar proporsional. Aturan gameplay, input, mode, gerakan ular, obstacle, special food, dan skor tidak diubah.

## Revisi V5 — tata letak

Versi V5 hanya memperbaiki tata letak teks. Main Menu, HUD, Pause, dan Game Over diberi jarak baris yang konsisten untuk font sans-serif normal. Area HUD dibuat 12 px tinggi; arena bermain bergeser turun satu sel. Ukuran dasar font TrueType PC disesuaikan menjadi 8 px logis agar selaras dengan tinggi font raster di FPGA. Kontrol dan logika gameplay tidak diubah.


## Diagnostik keyboard pada 7-segment (V6)

- Pada Basys 3, tekan F1 untuk mengubah 7-segment fisik dari tampilan skor ke Keyboard Input Monitor.
- Tekan F1 lagi untuk kembali ke tampilan skor. Mode diagnostik dapat diaktifkan dari Main Menu, Gameplay, Pause, atau Game Over.
- Empat digit 7-segment Basys 3 menampilkan 10 bit terbawah KEYEVT: bit 9 = tombol dilepas (F0), bit 8 = tombol extended (E0), bit 7:0 = scancode.
- Pada versi PC, nilai 7-segment tidak ditampilkan di jendela game atau judul jendela. Fitur pemantauan scancode ditujukan untuk 7-segment fisik di Basys 3.
- Contoh: W ditekan = `001D`; W dilepas = `021D`; panah atas ditekan = `0175`; panah atas dilepas = `0375`.
- Pada PC SDL2, HAL kini mencatat event tekan dan lepas dengan format yang sama agar mode diagnostik dapat diuji sebelum board.

## Optimasi V6.1.1: gerakan ular lebih halus

Animasi visual ular kini diinterpolasi pada koordinat piksel selama interval gerak grid. Loop utama tetap tersinkronisasi dengan `wait_vsync()` pada 60 FPS; akibatnya gambar ular dapat berpindah beberapa piksel setiap frame, sedangkan logika tabrakan dan skor tetap diproses sekali per langkah grid. Posisi piksel yang digambar pada frame sebelumnya disimpan untuk memulihkan area tersebut ke pola latar, lalu makanan dan ular digambar kembali. Warna tiap segmen badan disimpan pada slot ring-buffer agar tidak berkedip saat bergerak. Jika posisi piksel tidak berubah pada frame tertentu, penulisan framebuffer dilewati. Pendekatan ini menghindari penghapusan seluruh framebuffer pada setiap frame. Pada Wrap Mode, transisi dari tepi satu sisi ke sisi berlawanan tetap berupa perpindahan langsung.

Batas resolusi framebuffer Basys 3 tetap 160 × 120 piksel (setiap piksel diperbesar 4 × 4 pada VGA 640 × 480); interpolasi memperhalus gerakan, tetapi tidak meningkatkan resolusi detail gambar.
