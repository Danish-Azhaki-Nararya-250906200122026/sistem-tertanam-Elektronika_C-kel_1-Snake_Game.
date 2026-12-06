<div align="center">

# 🐍 Snake Arcade: Evolution (Overdrive)

**Game 2D pada Prosesor RISC-V RV32I di FPGA Basys 3 (output VGA, kontrol keyboard)**

Proyek Akhir **Sistem Tertanam** · Sarjana Terapan Teknik Elektronika · FV UNY · Semester Gasal 2026/2027

![ISA](https://img.shields.io/badge/ISA-RISC--V%20RV32I-283272?logo=riscv&logoColor=white)
![FPGA](https://img.shields.io/badge/FPGA-Basys%203%20(XC7A35T)-green)
![HDL](https://img.shields.io/badge/HDL-VHDL-blue)
![C](https://img.shields.io/badge/Software-C%20freestanding-orange)
![Vivado](https://img.shields.io/badge/Vivado-2026.1-red)

</div>

---

## Informasi Proyek

| | |
| --- | --- |
| **Mata kuliah** | Sistem Tertanam |
| **Kelas / Kelompok** | Kelas C · **Kelompok 01** |
| **Game** | Snake (Snake Arcade: Evolution, Overdrive) |
| **Dosen pengampu** | Faris Yusuf Baktiar, M.Cs. |
| **Platform** | Digilent Basys 3 (Artix-7 XC7A35T) · Vivado 2026.1 · RISC-V GCC (xPack) · SDL2 |
| **🎥 Video demo (YouTube)** | https://youtu.be/TqnmZbVbMOU?si=QK_YOsAjrQ1kxq6W |
| **Judul video** | `[Sistem Tertanam C] Kelompok 01 — Snake Game di RISC-V FPGA` |

### Anggota Kelompok

| No | Nama | NIM | Kontribusi utama |
| :-: | --- | --- | --- |
| 1 | Faiza Julia Rahma | 25090620002 | Pencarian ide, Dokumentasi, Upload Video Youtube, Melengkapi Readme, Pengujian dengan basys 3 pada pembuatan game awal dan akhir, Penyusunan Laporan AKhir |
| 2 | Muhammad Syawalino A. | 25090620006 | Pencarian ide, pembuatan game Snake dari awal (sw/game/game.c: mode, logika gerak, tabrakan, antarmuka) |
| 3 | Danish Azhaki Nararya | 25090620012 | Pencarian ide, finalisasi game (perbaikan, penyempurnaan, build akhir), pengelolaan repositori GitHub |
| 4 | Carolina Yessa Eka N. | 25090620013 | Pencarian ide, Dokumentasi, Melengkapi Readme, Pengujian dengan basys 3 pada pembuatan game akhir, Penyusunan Laporan AKhir |
| 5 | Evra Ahnaf Yolan | 25090620014 | Pencarian ide, Dokumentasi, Melengkapi Readme, Pengujian dengan basys 3 pada pembuatan game awal dan akhir, Penyusunan Laporan AKhir |


## Daftar Isi

1. [Ringkasan](#1-ringkasan)
2. [Fitur yang Selesai](#2-fitur-yang-selesai)
3. [Kontrol Keyboard dan Board](#3-kontrol-keyboard-dan-board)
4. [Cara Build dan Menjalankan](#4-cara-build-dan-menjalankan)
5. [Tugas Hardware RISC-V](#5-tugas-hardware-risc-v)
6. [Arsitektur SoC dan Peta Memori](#6-arsitektur-soc-dan-peta-memori)
7. [Hasil Implementasi FPGA](#7-hasil-implementasi-fpga)
8. [Struktur Repositori](#8-struktur-repositori)
9. [Referensi HAL](#9-referensi-hal)
10. [Pemecahan Masalah](#10-pemecahan-masalah)
11. [Sumber, Atribusi, dan Alat Bantu](#11-sumber-atribusi-dan-alat-bantu)
12. [Referensi](#12-referensi)

---
## 1. Ringkasan

Proyek ini mengembangkan game **Snake Arcade: Evolution (Overdrive)**, sebuah game 2D yang berjalan pada **SoC RISC-V RV32I** yang diimplementasikan sendiri di FPGA **Digilent Basys 3** (Artix-7 XC7A35T). Proyek ini merupakan proyek akhir mata kuliah Sistem Tertanam, dengan tujuan memperlihatkan bagaimana sebuah sistem tertanam lengkap bekerja: prosesor menjalankan program dari memori, membaca masukan dari keyboard, menulis keluaran ke layar dan 7-segment, dan harus menyelesaikan seluruh logika game tepat waktu pada setiap frame.

Dari sisi perangkat keras, prosesor RV32I bertipe *multi-cycle* berjalan pada clock 25 MHz dan mengeksekusi program C yang disimpan di Block RAM 32 KB. Prosesor berkomunikasi dengan semua periferal hanya lewat instruksi `lw`, `sw`, dan `sb` ke alamat tertentu (*memory-mapped I/O*). Keyboard USB dibaca melalui chip PIC24 pada board yang meniru protokol PS/2, kemudian diterjemahkan menjadi status tombol yang dapat dibaca prosesor, termasuk dua tombol yang ditekan bersamaan. Gambar digambar ke framebuffer 160×120 piksel (RGB332) yang diperbesar empat kali oleh pengendali VGA menjadi 640×480 pada 60 Hz, sedangkan skor ditampilkan juga di 7-segment board.

Dari sisi perangkat lunak, game ditulis dalam bahasa C tanpa pustaka standar (tanpa `printf` dan `malloc`) dan hanya memanfaatkan fungsi pada `sw/common/hal.h`. Karena itu, **program yang sama** dapat dijalankan di laptop lewat jendela SDL2 untuk uji cepat, lalu di-*cross-compile* dengan xPack RISC-V GCC untuk dijalankan di Basys 3. Struktur data bersifat statis, badan ular disimpan sebagai *ring buffer*, dan gerak disinkronkan 60 FPS dengan `wait_vsync()`. Karena RV32I tidak memiliki instruksi perkalian dan pembagian, perhitungan dibuat sehemat mungkin dengan operasi geser dan *masking*, sementara hanya bagian layar yang berubah yang digambar ulang agar tampilan tidak berkedip.

Game menyediakan tiga mode yang dipilih dari menu. **Boss Mode** menantang pemain melawan boss berukuran 3×3 sel dengan enam pola serangan dan tiga tingkat kesulitan, memakai tembakan plasma dan tabrakan saat *boost*. **Challenge** menambahkan rintangan yang bertambah tiap level serta ranjau. **Wrap Arena** meniadakan dinding sehingga ular muncul di sisi seberang arena dengan kecepatan lebih tinggi. Di semua mode terdapat level kecepatan, energi dan boost, combo, serta item Fever, Trim, dan Mine. Antarmuka mencakup halaman muka, menu, layar jeda, dan layar *game over* dengan skor, rekor, dan combo maksimum, yang diatur oleh sebuah *state machine*.


| Main Menu | Pilih kesulitan Boss Mode |
| :-: | :-: |
| ![Main Menu](docs/screenshots/01-menu.png) | ![Pilih kesulitan](docs/screenshots/02-pilih-kesulitan.png) |
| **Boss Mode** (boss menembak, HUD energi dan HP) | **Challenge Mode** (rintangan, skor, combo ×3) |
| ![Boss Mode](docs/screenshots/03-boss-mode.png) | ![Challenge Mode](docs/screenshots/04-challenge-mode.png) |

<p align="center"><img src="docs/screenshots/05-game-over.png" width="48%" alt="Game Over"><br><sub><b>Game Over</b> dengan skor, rekor, dan combo maksimum</sub></p>

<sub>Tangkapan layar adalah isi framebuffer 160×120 dari `sw/game/game.c` (font raster yang sama dengan versi FPGA), diperbesar 4× menjadi 640×480 seperti keluaran VGA. Bukan foto board; foto board dan monitor VGA dilampirkan di laporan.</sub>

## 2. Fitur yang Selesai

### Fitur wajib Snake (Jobsheet G.2 dan syarat umum G)

| Persyaratan | Status | Keterangan |
| --- | :-: | --- |
| Ular bergerak terus ke 4 arah (panah atau WASD) | ✅ | Arah disimpan sebagai dx, dy. Input dibaca tiap frame lewat key_down(), arah baru dipakai pada langkah grid berikutnya, dan arah berlawanan 180° ditolak. |
| Makanan muncul di posisi acak (`rand16()`), tidak di atas ular | ✅ | Posisi diambil dengan masking (& 63, & 31), diulang bila di luar arena atau sel tidak kosong. Tanpa % agar tidak memanggil rutinitas software yang lambat. |
| Ular memanjang saat makan | ✅ | Saat makan, ekor ring buffer tidak dimajukan sehingga panjang bertambah satu ruas. |
| Mati saat menabrak dinding atau badan sendiri | ✅ | Boss Mode dan Challenge: keluar batas = game over. Wrap Arena: koordinat dibungkus (tanpa dinding). Tabrakan badan sendiri berlaku di semua mode. |
| Dikendalikan keyboard, minimal 3 tombol berbeda | ✅ | W/A/S/D, panah, Enter, Space, P, Esc, F1. btnU/D/L/R/C di board sebagai cadangan. |
| Gerak sinkron 60 FPS dengan `wait_vsync()` | ✅ | Loop utama wait_vsync() → input → update → draw. Ular maju satu sel tiap beberapa frame (interval mengecil seiring level). Posisi piksel diinterpolasi agar gerak halus. |
| Skor tampil di VGA **dan** 7-segment | ✅ | VGA: HUD di baris atas. 7-segment: score_show(). Tekan F1 untuk beralih ke Keyboard Input Monitor. |
| Kondisi game over dan main ulang tanpa reset board | ✅ | State machine kembali ke permainan lewat Enter/Space, atau ke menu lewat Esc. Rekor tersimpan di RAM selama board menyala. |
| Badan ular sebagai *ring buffer* koordinat | ✅ | 1024 slot menyimpan indeks sel. Kepala ditambah di head, ekor maju di tail. Tidak ada penggeseran array. |

### Fitur bonus

- **Level kecepatan** naik seiring skor (setiap 12 poin, hingga level 9).
- **Rintangan** di arena (mode Challenge: 8 blok awal, bertambah tiap level, maks. 16) dan **ranjau**.
- **Mode tanpa dinding** (Wrap Arena: tembus ke sisi seberang).
- **Skor tertinggi** selama board menyala (disimpan di RAM).
- **Boss Mode**: melawan boss 3×3 sel dengan 6 pola serangan, 3 tingkat kesulitan (Normal HP 8, Hard HP 12, Extreme HP 10 dengan perisai), menembak plasma, dan bonus skor saat menang.
- **Energi dan Boost**, **combo** hingga ×4, serta item taktis **Fever**, **Trim**, dan **Mine**.

### Pengembangan antarmuka (Jobsheet G.4)

- **Halaman muka**: Judul "OVERDRIVE Snake Evolution", nama kelompok, skor tertinggi, petunjuk tombol. Terlihat jalan di Basys 3 pada foto menu.
- **Menu** A/D ganti mode, W/S pilih kesulitan (Boss Mode), Enter konfirmasi.
- **Layar jeda** Tombol P; Enter melanjutkan, Esc ke menu.
- *State machine*: `MENU → (PILIH KESULITAN) → MAIN ⇄ JEDA → GAME OVER → MENU`.
- Teks sans-serif (TrueType di PC, font raster 8 px tertanam di FPGA), HUD, efek visual, dan **Keyboard Input Monitor** di 7-segment.

### Mekanik singkat

| Elemen | Aturan |
| --- | --- |
| Energi | Maks. 15; bertambah saat makan. Tahan `Space` untuk *boost* selama energi ada. |
| Combo | Makan beruntun dalam 240 frame (4 detik) menaikkan pengali hingga ×4; boost menggandakan poin. |
| Fever (kotak cyan) | Ular memanjang, +5 poin (+10 saat boost), energi penuh; di Boss Mode melukai boss. |
| Trim (plus magenta) | Memendekkan ular hingga 3 segmen (minimum panjang awal), +3 poin. |
| Mine (titik merah) | **Game over** bila disentuh tanpa boost; saat boost: +4 poin dan +2 energi. |
| Item | Muncul acak setelah makan, hilang setelah 320 frame. |
| Boss | Fase AI `Patrol → Telegraph → Dive → Stun → Retreat`. Makan saat boost melukai boss atau memecahkan perisainya. |

Grid permainan **40 × 30 sel** (sel 4×4 piksel), baris atas untuk HUD. Semua struktur data statis (tanpa `malloc` dan `printf`). Hanya sel yang berubah yang digambar ulang sehingga layar tidak berkedip.

## 3. Kontrol Keyboard dan Board

### Keyboard

| Tombol | Menu | Saat bermain | Jeda / Game over |
| --- | --- | --- | --- |
| `W A S D` / panah | `A`/`D` ganti mode; `W`/`S` pilih kesulitan | Gerak ular | — |
| `Enter` | Mulai / konfirmasi | Tembak plasma | Lanjut (jeda) / main lagi (game over) |
| `Space` | Mulai / konfirmasi | **Boost** (tahan) | Main lagi (game over) |
| `P` | — | Jeda | Lanjut |
| `Esc` | Kembali | Ke menu | Ke menu |
| `F1` | Alihkan 7-segment: skor ⇄ Keyboard Input Monitor | sama | sama |
| `F11` / `Alt+Enter` | *(PC saja)* layar penuh | sama | sama |
| `F12` | *(PC saja)* simpan `screenshot.ppm` | sama | sama |

### Board Basys 3

| Kontrol | Fungsi |
| --- | --- |
| `SW15` | Atas = prosesor ditahan reset, **bawah = jalan** |
| `btnU/D/L/R` | Setara tombol panah |
| `btnC` | Setara `Enter` dan `Space` |
| `LED15` | Menyala bila prosesor berhenti (instruksi tak dikenal / `ecall`) |
| 7-segment | Skor, atau kode event keyboard (`F1`) |
| Port USB (J2) / VGA | Keyboard / monitor |

**Keyboard Input Monitor**: empat digit heksa menampilkan `KEYEVT[9:0]` (bit 9 = dilepas, bit 8 = *extended*, bit 7:0 = *scancode*). Contoh: `W` ditekan `001D`, dilepas `021D`; panah atas ditekan `0175`.

## 4. Cara Build dan Menjalankan

### Prasyarat

| Kebutuhan | Keterangan |
| --- | --- |
| Git, Make, GCC, Python 3, SDL2, SDL2_ttf | Windows: terminal **MSYS2 UCRT64**<br>`pacman -S make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-SDL2_ttf`<br>Ubuntu: `sudo apt install build-essential make git python3 libsdl2-dev libsdl2-ttf-dev` |
| RISC-V GCC (xPack) | `riscv-none-elf-gcc` di `PATH` (Ubuntu apt: tambahkan `CROSS=riscv64-unknown-elf-`) |
| Vivado 2026.1 | Sintesis dan bitstream |
| Basys 3, monitor VGA, keyboard USB | Perangkat uji |
| GHDL + GTKWave | Opsional, untuk `make sim` |

### Clone

```bash
git clone https://github.com/Danish-Azhaki-Nararya-250906200122026/sistem-tertanam-Elektronika_C-kel_1-Snake_Game..git
cd sistem-tertanam-Elektronika_C-kel_1-Snake_Game.
```

### a. Jalankan di laptop (uji cepat)

```bash
make pc APP=game        # game Snake
make pc                 # demo bawaan
make pc APP=selftest    # uji instruksi prosesor
HAL_FULLSCREEN=1 make pc APP=game   # langsung layar penuh
```

### b. Jalankan di Basys 3

```bash
make rv APP=game        # compile RISC-V -> hw/mem/program_init.vhd dan build/game.lst
```

Lalu di **Vivado 2026.1 → Tcl Console** (gunakan garis miring `/`):

```tcl
cd C:/lokasi/proyek
source hw/vivado/create_project.tcl       ;# sekali saja
source hw/vivado/build_bitstream.tcl      ;# bitstream + laporan ke release/
```

1. *Open Hardware Manager → Auto Connect → Program Device* → pilih `release/rv32_game.bit`.
2. Turunkan **SW15**. Sambungkan VGA dan keyboard USB.

Setiap kali kode C berubah, ulangi `make rv APP=game` dan sintesis ulang bitstream, karena program disimpan sebagai isi awal Block RAM.

### c. Simulasi (opsional)

```bash
make sim APP=demo FRAMES=3        # hasil: build/frame.png
```

| Target | Fungsi |
| --- | --- |
| `make pc [APP=…]` | Build dan jalankan di laptop (x86 + SDL2) |
| `make rv [APP=…]` | Compile RISC-V, tulis `hw/mem/program_init.vhd` |
| `make sim [APP=…] [FRAMES=n]` | Simulasi SoC dengan GHDL |
| `make clean` | Hapus `build/` |

## 5. Tugas Hardware RISC-V

| Tugas | Dikerjakan? | File VHDL yang diubah | Testbench | Bukti |
| --- | :-: | --- | --- | --- |
| Ekstensi M (`mul`, `div`, `rem`) | ☐ | `rv_pkg.vhd`, `alu.vhd`, `rv32i_core.vhd` | `selftest` dengan `MARCH=rv32im` | Selisih siklus per frame |
| Periferal suara PWM (Pmod, `0x2000_0020`+) | ☐ | `soc.vhd`, `top_basys3.vhd`, `basys3.xdc`, `hal*.{h,c}` | _isi_ | Video dengan suara |
| Periferal timer 32 bit | ✅ | _isi_ | _isi_ | Tabel pengukuran `game_update` |
| Framebuffer 1 bit/piksel | ☐ | `fb_mem.vhd`, `vga_fb.vhd`, `gfx.c` | _isi_ | Perbandingan pemakaian BRAM |
| Instruksi kustom (`custom-0`) | ☐ | `rv32i_core.vhd` | _isi_ | Perbandingan jumlah instruksi |

**Deskripsi rancangan, potongan VHDL, dan hasil testbench:** _tuliskan di sini atau tautkan ke berkas dokumentasi_.

## 6. Arsitektur SoC dan Peta Memori

```mermaid
flowchart LR
    CLK["clk 100 MHz"] --> MMCM["MMCM → 25 MHz"]
    MMCM --> CORE
    subgraph SOC["SoC (hw/top/soc.vhd)"]
        direction TB
        CORE["Inti RV32I multi-cycle<br/>alu · regfile · rv32i_core"]
        BUS{{"Bus MMIO"}}
        MEM["main_mem 32 KB"]
        FB["fb_mem 160×120 RGB332"]
        CORE --- BUS
        BUS --- MEM
        BUS --- FB
        BUS --- PER["BTN · SW · LED · SEG7<br/>FRAME · RAND · KEYEVT · KEYS"]
    end
    FB --> VGA["vga_fb"] --> MON(("Monitor VGA"))
    KBD(("Keyboard USB→PS/2")) --> PS2["ps2_rx"] --> KS["key_state"] --> BUS
    PER --> SEG(("7-segment · LED"))
```

Inti **multi-cycle** dengan tiga keadaan: `S_FETCH` (alamat PC ke memori), `S_EXEC` (decode, ALU, tulis register/store, hitung PC), dan `S_LOAD` (khusus load). Instruksi ALU, branch, jump, dan store butuh 2 siklus; load butuh 3 siklus. Pada clock 25 MHz, prosesor menjalankan sekitar 10 juta instruksi per detik atau sekitar 160.000 instruksi per frame (60 FPS).

Prosesor mengakses periferal **hanya lewat instruksi `lw`/`sw`/`sb`** ke alamat berikut:

| Alamat | Isi | Akses |
| --- | --- | --- |
| `0x0000_0000`–`0x0000_7FFF` | Memori utama 32 KB: program, data, stack | baca/tulis |
| `0x1000_0000`–`0x1000_4AFF` | Framebuffer 160×120, 1 byte/piksel RGB332 | baca/tulis |
| `0x2000_0000` | BTN: bit 0–4 = U, D, L, R, C | baca |
| `0x2000_0004` | SW: 16 sakelar | baca |
| `0x2000_0008` | LED: 16 LED | tulis |
| `0x2000_000C` | SEG7: 4 digit heksa | tulis |
| `0x2000_0010` | FRAME: naik 1 setiap frame (60 Hz) | baca |
| `0x2000_0014` | RAND: LFSR 16 bit | baca |
| `0x2000_0018` | KEYEVT: event keyboard terakhir | baca |
| `0x2000_0100`–`0x2000_011C` | KEYS: 256 bit status tombol | baca |

Piksel (x, y) berada di `0x1000_0000 + y*160 + x`; warna RGB332 `rrrgggbb` (`0x00` hitam, `0xFF` putih, `0xE0` merah, `0x1C` hijau, `0x03` biru). Contoh akses dari C (`sw/hal_rv.c`):

```c
#define IO(off) (*(volatile uint32_t *)(0x20000000u + (off)))
IO(0x008) = 0x00FF;                                        /* nyalakan LED0-LED7 */
((volatile uint8_t *)0x10000000)[5*160 + 10] = 0xE0;       /* piksel (10,5) merah */
```

Program dikompilasi menjadi `hw/mem/program_init.vhd` oleh `tools/bin2vhd.py` dan menjadi isi awal memori utama. Hasil disassembly ada di `build/game.lst` (dibuat saat `make rv`).

## 7. Hasil Implementasi FPGA

Hasil *routed* `top_basys3` pada XC7A35T-1CPG236C (Vivado 2026.1), dari `release/utilization.txt` dan `release/timing_summary.txt`:

| Sumber daya | Terpakai | Tersedia | Persentase |
| --- | ---: | ---: | ---: |
| Slice LUT | 1.699 | 20.800 | 8,17 % |
| Slice Register (FF) | 618 | 41.600 | 1,49 % |
| Block RAM Tile | 16 | 50 | 32,00 % |
| DSP | 0 | 90 | 0 % |
| WNS | +22,616 ns | — | — |

Timing pada clock inti 25 MHz (periode 40 ns): WHS +0,027 ns, 0 endpoint gagal dari 2.387, *all user specified timing constraints are met*.

> ⚠️ **Perbarui sebelum pengumpulan.** Berkas di `release/` saat ini bertanggal **18 November 2026** dan belum tentu berasal dari build game terakhir. Jalankan `make rv APP=game`, lalu `source hw/vivado/build_bitstream.tcl`, dan *commit* hasilnya. Penilaian memakai *commit* terakhir sebelum batas waktu.

Isi `release/`: `rv32_game.bit`, `utilization.txt`, `timing_summary.txt`.

## 8. Struktur Repositori

```
.
├── hw/                     Hardware (VHDL)
│   ├── core/               rv_pkg, alu, regfile, rv32i_core
│   ├── mem/                main_mem (32 KB), fb_mem, program_init (otomatis)
│   ├── periph/             vga_fb, ps2_rx, key_state, seg7_hex
│   ├── top/                soc (bus MMIO), top_basys3, basys3.xdc
│   ├── sim/                tb_soc (testbench + "kamera" VGA)
│   └── vivado/             create_project.tcl, build_bitstream.tcl
├── sw/                     Software (C)
│   ├── common/             hal.h, keys.h, gfx.c, font*.h, libmini.c, crt0.S, link.ld
│   ├── hal_rv.c · hal_pc.c HAL FPGA (MMIO) dan HAL laptop (SDL2)
│   ├── demo/ · selftest/   demo bawaan dan uji instruksi prosesor
│   └── game/               game.c (Snake Arcade: Evolution)
├── tools/                  bin2vhd.py, ppm2png.py, gen_font.py
├── release/                bitstream dan laporan Vivado
├── Makefile
└── *.md                    SNAKE_PROJECT_NOTES, SNAKE_EVOLUTION_CHANGELOG, OPTIMIZATION_V6_1_1
```

`build/` dibuat otomatis dan diabaikan Git. Catatan pengembangan lama (`SNAKE_*.md`, `OPTIMIZATION_V6_1_1.md`) menjelaskan versi awal game (Classic/Challenge/Wrap); untuk fitur terbaru rujuk README ini.

## 9. Referensi HAL

| Fungsi | Keterangan |
| --- | --- |
| `hal_init()` | Panggil sekali di awal `main()` |
| `wait_vsync()` | Tunggu frame berikutnya (60 FPS) dan perbarui status tombol |
| `frame_count()`, `rand16()` | Penghitung frame; angka acak 0–65535 |
| `fb_clear`, `fb_pixel`, `fb_get` | Layar dan piksel |
| `fb_rect`, `fb_frame`, `fb_sprite` | Kotak terisi, garis tepi, gambar 1 bit |
| `fb_text`, `fb_text_big`, `fb_text_width` | Teks dan pengukuran lebar |
| `fb_number`, `fb_hex` | Angka desimal / heksa |
| `key_down(k)`, `key_pressed(k)` | Tombol ditahan / baru ditekan |
| `key_last_event()` | Event keyboard terakhir |
| `score_show(a,b)`, `led_set`, `sw_read`, `seg7_hex` | 7-segment, LED, sakelar |

Aturan pemrograman: tanpa `printf`/`malloc`; RV32I tanpa kali/bagi (dihitung software oleh `libmini.c`, gunakan geser bila bisa); jangan `fb_clear()` tiap frame; program + data maksimum sekitar 28 KB.

## 10. Pemecahan Masalah

| Gejala | Penyebab / solusi |
| --- | --- |
| Layar hitam, LED15 mati | `SW15` masih di atas (reset). Turunkan. |
| LED15 menyala | Instruksi tak dikenal. Pastikan `MARCH=rv32i` kecuali ekstensi M sudah dibuat. |
| Monitor "No signal" | Periksa kabel VGA; coba monitor lain. |
| Keyboard tidak terbaca di board | Keyboard tidak kompatibel dengan chip USB→PS/2 Basys 3. Tekan `F1` dan lihat 7-segment; bila tidak berubah, ganti keyboard (yang sederhana/lama lebih mudah). Tombol board tetap bisa dipakai. |
| `riscv-none-elf-gcc: command not found` | Folder `bin` xPack belum masuk `PATH`. |
| `sdl2-config: command not found` | Windows: pakai **MSYS2 UCRT64**. Linux: `sudo apt install libsdl2-dev`. |
| `SDL_ttf.h` tidak ditemukan / `undefined reference to TTF_*` | Pasang SDL2_ttf (`pacman -S --needed mingw-w64-ucrt-x86_64-SDL2_ttf` atau `libsdl2-ttf-dev`), lalu `make clean` dan build ulang. |
| Program terlalu besar | Kurangi data/array besar (batas sekitar 28 KB). |

## 11. Sumber, Atribusi, dan Alat Bantu

Sesuai ketentuan jobsheet, seluruh sumber kode, aset, dan alat bantu wajib disebutkan.

| Komponen | Sumber |
| --- | --- |
| SoC RV32I, VHDL periferal, HAL, perkakas (`tools/`), `Makefile`, skrip Vivado, `demo`, `selftest` | **RV32 Game Kit** dari dosen pengampu (Faris Yusuf Baktiar, M.Cs.) |
| `sw/game/game.c` (game Snake) dan pengembangan antarmuka | Dikembangkan oleh Kelompok 01 |
| Pustaka SDL2 dan SDL2_ttf (versi PC) | Open source, [libsdl.org](https://www.libsdl.org/) |
| Font TrueType (Segoe UI, fallback Arial/Tahoma) | Font sistem Windows, tidak disertakan di repositori |
| Font raster `sw/common/font_sans.h` | _isi: dibuat dengan `tools/gen_font.py` / sumber lain_ |
| Alat bantu AI | _isi: sebutkan alat (mis. nama model), bagian yang dibantu, dan bagaimana hasilnya diverifikasi_ |
| Kode/aset dari internet lainnya | _isi, atau tulis "tidak ada"_ |

## 12. Referensi

- S. Harris & D. Harris, *Digital Design and Computer Architecture: RISC-V Edition*, Morgan Kaufmann, 2021 (Bab 6, 7, 9).
- S. Harris & D. Harris, *Digital Design and Computer Architecture: ARM Edition*, Morgan Kaufmann, 2015.
- F. Bruno, *FPGA Programming for Beginners*, Packt, 2021 (Bab 9 VGA, Bab 10 keyboard PS/2).
- Digilent, *Basys 3 Reference Manual*. https://digilent.com/reference/programmable-logic/basys-3/reference-manual
- xPack Project, *GNU RISC-V Embedded GCC*. https://xpack-dev-tools.github.io/riscv-none-elf-gcc-xpack/
- Compiler Explorer. https://godbolt.org
