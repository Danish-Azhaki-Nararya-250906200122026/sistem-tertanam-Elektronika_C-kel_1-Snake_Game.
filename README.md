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
| **Kelas / Kelompok** | Kelas C1 · **Kelompok 01** |
| **Game** | Snake (`Snake Arcade: Evolution — Overdrive`) |
| **Dosen pengampu** | Faris Yusuf Baktiar, M.Cs. |
| **Platform** | Digilent Basys 3 (Artix-7 XC7A35T) · Vivado 2026.1 · RISC-V GCC (xPack) · SDL2 |
| **Repositori GitHub** | https://github.com/Danish-Azhaki-Nararya-250906200122026/sistem-tertanam-Elektronika_C-kel_1-Snake_Game..git |
| **🎥 Video demo (YouTube)** | https://youtu.be/TqnmZbVbMOU |
| **Judul video** | `[Sistem Tertanam C] Kelompok 01 — Snake Game di RISC-V FPGA` |

### Anggota Kelompok

| No | Nama | NIM | Kontribusi Utama |
| :-: | --- | --- | --- |
| 1 | Faiza Julia Rahma | 25090620002 | Pencarian ide, dokumentasi, unggah video YouTube, melengkapi README, pengujian Basys 3 (awal & akhir), penyusunan laporan akhir |
| 2 | M. Syawalino Anandra | 25090620006 | Pencarian ide, perancangan & penulisan awal game Snake (`sw/game/game.c`: mode, logika gerak, tabrakan, antarmuka) |
| 3 | Danish Azhaki Nararya | 25090620012 | Pencarian ide, finalisasi & optimasi game, integrasi tugas hardware `cycle_timer`, build akhir bitstream, pengelolaan repositori GitHub |
| 4 | Carolina Yessa Eka N. | 25090620013 | Pencarian ide, dokumentasi, melengkapi README, pengujian Basys 3 (tahap akhir), penyusunan laporan akhir |
| 5 | Evra Ahnaf Yolan | 25090620014 | Pencarian ide, dokumentasi, melengkapi README, pengujian Basys 3 (awal & akhir), penyusunan laporan akhir |

> Kontribusi setiap anggota juga tercatat pada riwayat *commit* repositori GitHub ini.

---

## Daftar Isi

1. [Ringkasan & Tangkapan Layar](#1-ringkasan--tangkapan-layar)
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

## 1. Ringkasan & Tangkapan Layar

Proyek ini mengembangkan game **Snake** yang berjalan pada **SoC RISC-V RV32I** yang diimplementasikan di FPGA Basys 3. Prosesor menjalankan program C dari memori internal (32 KB Block RAM), membaca keyboard PS/2 dan tombol board lewat *memory-mapped I/O*, menggambar ke framebuffer 160×120 (RGB332) yang ditampilkan ke monitor VGA 640×480 @ 60 Hz, dan menampilkan skor pada *7-segment*.

Kode game hanya memakai fungsi di `sw/common/hal.h`, sehingga **program yang sama** berjalan di laptop (jendela SDL2, untuk uji cepat) maupun di Basys 3.

### Tangkapan Layar Antarmuka & Gameplay (`docs/screenshots/`)

| Halaman Muka / Main Menu | Pilih Kesulitan Boss Mode |
| :-: | :-: |
| ![Main Menu](docs/screenshots/01-menu.png) | ![Pilih Kesulitan Boss Mode](docs/screenshots/02-pilih-kesulitan.png) |
| **Boss Mode** (Boss 3×3 menembak, HUD energi & HP) | **Challenge Mode** (Rintangan dinamis, skor, combo ×3) |
| ![Boss Mode](docs/screenshots/03-boss-mode.png) | ![Challenge Mode](docs/screenshots/04-challenge-mode.png) |

<p align="center">
  <img src="docs/screenshots/05-game-over.png" width="52%" alt="Game Over"><br>
  <sub><b>Game Over</b> — menampilkan skor akhir, skor tertinggi (rekor), dan combo maksimum dengan opsi main lagi</sub>
</p>

> **Catatan:** Tangkapan layar di atas adalah hasil render framebuffer 160×120 dari `sw/game/game.c` (menggunakan font raster yang sama dengan versi FPGA), diperbesar 4× menjadi 640×480 seperti keluaran VGA monitor. Foto fisik board Basys 3 dan monitor VGA dilampirkan pada Laporan Akhir dan Video Demo YouTube.

## 2. Fitur yang Selesai

### Fitur Wajib Snake (Jobsheet G.2 dan Syarat Umum G)

| Persyaratan | Status | Keterangan |
| --- | :-: | --- |
| Ular bergerak terus ke 4 arah (panah atau WASD) | ✅ | Input 4 arah dengan penolakan balik arah 180° |
| Makanan muncul di posisi acak (`rand16()`), tidak di atas ular | ✅ | Masking bit + cek grid hunian hingga 64 percobaan + fallback penyisiran |
| Ular memanjang saat makan | ✅ | Panjang bertambah tiap makanan dan item Fever |
| Mati saat menabrak dinding atau badan sendiri | ✅ | Dinding aktif di Boss Mode & Challenge; Wrap Arena tanpa dinding |
| Dikendalikan keyboard, minimal 3 tombol berbeda | ✅ | W/A/S/D, panah, Enter, Space, P, Esc, F1 (+ cadangan `btnU/D/L/R/C`) |
| Gerak sinkron 60 FPS dengan `wait_vsync()` | ✅ | Loop utama tersinkronisasi vblank 60 Hz |
| Skor tampil di VGA **dan** 7-segment | ✅ | Skor real-time di HUD VGA dan 4 digit 7-segment |
| Kondisi game over dan main ulang tanpa reset board | ✅ | Layar Game Over / You Win dengan tombol `Space`/`Enter` untuk main ulang |
| Badan ular sebagai *ring buffer* koordinat | ✅ | Ring buffer statis 1024 slot indeks sel (tanpa `malloc`) |

### Fitur Bonus

- **Level kecepatan** naik seiring skor (setiap 12 poin, hingga level 9).
- **Rintangan** di arena (mode Challenge: 8 blok awal, bertambah tiap level hingga maks. 16) dan **ranjau (Mine)**.
- **Mode tanpa dinding** (*Wrap Arena*: tembus ke sisi seberang dengan kecepatan dasar lebih tinggi).
- **Skor tertinggi (*High Score*)** selama board menyala (disimpan di RAM statis).
- **Boss Mode**: melawan boss 3×3 sel dengan 6 pola serangan, 3 tingkat kesulitan (*Normal* HP 8, *Hard* HP 12, *Extreme* HP 10 dengan perisai), menembak plasma (`Enter`), dan bonus skor saat menang.
- **Energi dan Boost**, **combo** hingga ×4, serta item taktis **Fever**, **Trim**, dan **Mine**.

### Pengembangan Antarmuka (Jobsheet G.4)

- **Halaman muka**: judul *OVERDRIVE Snake Evolution*, nama kelompok, skor tertinggi, petunjuk tombol.
- **Menu** pemilihan mode (`Boss Mode`, `Challenge`, `Wrap Arena`) dan tingkat kesulitan (`Normal`, `Hard`, `Extreme`).
- **Layar jeda** (`P`) dan **layar game over / you win** dengan skor akhir, rekor, combo maks, dan pilihan main lagi.
- *State machine*: `MENU → (PILIH KESULITAN) → MAIN ⇄ JEDA → GAME OVER / YOU WIN → MENU`.
- Font sans-serif (TrueType di PC, font raster 8 px tertanam di FPGA), HUD informatif, interpolasi gerak halus antar-sel, dan **Keyboard Input Monitor** di 7-segment (`F1`).

### Mekanik Singkat

| Elemen | Aturan |
| --- | --- |
| Energi | Maks. 15; bertambah saat makan. Tahan `Space` untuk *boost* selama energi tersedia. |
| Combo | Makan beruntun dalam 240 frame (4 detik) menaikkan pengali hingga ×4; *boost* menggandakan poin. |
| Fever (kotak cyan) | Ular memanjang, +5 poin (+10 saat *boost*), energi penuh; di Boss Mode melukai boss. |
| Trim (plus magenta) | Memendekkan ular hingga 3 segmen (minimum panjang awal), +3 poin. |
| Mine (titik merah) | **Game over** bila disentuh tanpa *boost*; saat *boost*: +4 poin dan +2 energi. |
| Item | Muncul acak setelah makan, hilang setelah 320 frame. |
| Boss | Fase AI `Patrol → Telegraph → Dive → Stun → Retreat`. Plasma atau tabrakan saat *boost* melukai boss / memecahkan perisainya. |

## 3. Kontrol Keyboard dan Board

### Keyboard

| Tombol | Menu | Saat Bermain | Jeda / Game Over |
| --- | --- | --- | --- |
| `W A S D` / panah | `A`/`D` ganti mode; `W`/`S` pilih kesulitan | Gerak ular | — |
| `Enter` | Mulai / konfirmasi | Tembak plasma | Lanjut (jeda) / main lagi (game over) |
| `Space` | Mulai / konfirmasi | **Boost** (tahan) | Main lagi (game over) |
| `P` | — | Jeda | Lanjut |
| `Esc` | Kembali | Ke menu | Ke menu |
| `F1` | Alihkan 7-segment: skor ⇄ Keyboard Input Monitor | Alihkan 7-segment: skor ⇄ Keyboard Input Monitor | Alihkan 7-segment: skor ⇄ Keyboard Input Monitor |
| `F11` / `Alt+Enter` | *(PC saja)* layar penuh | *(PC saja)* layar penuh | *(PC saja)* layar penuh |
| `F12` | *(PC saja)* simpan `screenshot.ppm` | *(PC saja)* simpan `screenshot.ppm` | *(PC saja)* simpan `screenshot.ppm` |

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
| GHDL + GTKWave | Opsional, untuk `make sim` dan `make simtimer` |

### Clone

```bash
git clone https://github.com/Danish-Azhaki-Nararya-250906200122026/sistem-tertanam-Elektronika_C-kel_1-Snake_Game..git
cd sistem-tertanam-Elektronika_C-kel_1-Snake_Game.
```

### a. Jalankan di Laptop (Uji Cepat)

```bash
make pc APP=game                    # game Snake
make pc                             # demo bawaan
make pc APP=selftest                # uji instruksi prosesor
make pc APP=timer_test              # uji periferal timer
HAL_FULLSCREEN=1 make pc APP=game   # langsung layar penuh
```

### b. Jalankan di Basys 3

```bash
make rv APP=game        # compile RISC-V -> hw/mem/program_init.vhd dan build/game.lst
```

Lalu di **Vivado 2026.1 → Tcl Console** (gunakan garis miring `/`):

```tcl
cd C:/proyek/rv32-game-kit
source hw/vivado/create_project.tcl       ;# buat/perbarui proyek (menyertakan cycle_timer.vhd)
source hw/vivado/build_bitstream.tcl      ;# sintesis, implementasi, bitstream & laporan ke release/
```

1. *Open Hardware Manager → Auto Connect → Program Device* → pilih `release/rv32_game.bit`.
2. Turunkan **SW15**. Sambungkan VGA dan keyboard USB.

Setiap kali kode C berubah, ulangi `make rv APP=game` dan sintesis ulang bitstream, karena program disimpan sebagai isi awal Block RAM.

### c. Simulasi (GHDL / Vivado)

```bash
make sim APP=demo FRAMES=3        # simulasi SoC -> build/frame.png
make simtimer                     # simulasi self-checking periferal cycle_timer
```

| Target | Fungsi |
| --- | --- |
| `make pc [APP=…]` | Build dan jalankan di laptop (x86 + SDL2) |
| `make rv [APP=…]` | Compile RISC-V, tulis `hw/mem/program_init.vhd` |
| `make sim [APP=…] [FRAMES=n]` | Simulasi SoC dengan GHDL |
| `make simtimer` | Simulasi testbench `tb_cycle_timer.vhd` dengan GHDL |
| `make clean` | Hapus `build/` |

## 5. Tugas Hardware RISC-V

Tugas hardware yang dipilih: **Periferal Timer 32-bit (`cycle_timer`)** untuk mengukur jumlah siklus clock 25 MHz (resolusi 40 ns per hitungan) secara akurat pada perangkat keras.

| Tugas | Status | File yang Ditambahkan / Diubah | Testbench | Bukti |
| --- | :-: | --- | --- | --- |
| **Periferal timer 32-bit** | ✅ | `hw/periph/cycle_timer.vhd`, `hw/sim/tb_cycle_timer.vhd`, `hw/top/soc.vhd`, `hw/vivado/create_project.tcl`, `sw/common/hal.h`, `sw/hal_rv.c`, `sw/hal_pc.c`, `sw/timer_test/timer_test.c`, `Makefile` | `tb_cycle_timer.vhd` (5 skenario uji *self-checking*) | Program `timer_test` & pengukuran siklus `game_update` / `game_draw` |

### Rancangan & Integrasi MMIO
- **Entitas (`hw/periph/cycle_timer.vhd`)**: pencacah sinkron *unsigned* 32-bit (`cnt`) yang bertambah 1 setiap *rising edge* clock 25 MHz (periode 40 ns, meluap setelah $2^{32}$ siklus ≈ 171,8 detik).
- **Alamat MMIO (`0x2000_0020`)** pada `hw/top/soc.vhd` (dekoder `d_addr(7 downto 2) = "001000"`):
  - **Baca (`lw` -> `cycle_count()`)**: mengembalikan nilai `timer_cnt(31 downto 0)` dengan latensi 1 siklus.
  - **Tulis (`sw` -> `cycle_reset()`)**: menghasilkan pulsa `timer_clr = '1'` selama 1 siklus untuk mereset pencacah ke `0`.
- **Verifikasi Testbench (`hw/sim/tb_cycle_timer.vhd`)**: menguji 5 skenario (reset awal = 0, inkremen tepat 1 per siklus hingga 100 & 101, pulsa `clear` mengosongkan pencacah lalu lanjut menghitung, `rst` menimpa hitungan aktif, dan `clear` di tengah hitungan).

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
        BUS --- PER["BTN · SW · LED · SEG7 · CYCLE<br/>FRAME · RAND · KEYEVT · KEYS"]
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
| `0x2000_0020` | CYCLE: penghitung siklus clock 32 bit (tulis = reset ke 0) | baca/tulis |
| `0x2000_0100`–`0x2000_011C` | KEYS: 256 bit status tombol | baca |

Piksel (x, y) berada di `0x1000_0000 + y*160 + x`; warna RGB332 `rrrgggbb` (`0x00` hitam, `0xFF` putih, `0xE0` merah, `0x1C` hijau, `0x03` biru). Contoh akses dari C (`sw/hal_rv.c`):

```c
#define IO(off) (*(volatile uint32_t *)(0x20000000u + (off)))
IO(0x008) = 0x00FF;                                        /* nyalakan LED0-LED7 */
((volatile uint8_t *)0x10000000)[5*160 + 10] = 0xE0;       /* piksel (10,5) merah */
```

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

> ⚠️ **Catatan Sinkronisasi `release/`:** Setelah menerapkan `cycle_timer.vhd` ke proyek Vivado (`source hw/vivado/create_project.tcl`), pastikan menjalankan `make rv APP=game` diikuti `source hw/vivado/build_bitstream.tcl` agar berkas di `release/` (`rv32_game.bit`, `utilization.txt`, `timing_summary.txt`) memuat periferal `cycle_timer` dan program game terbaru sebelum batas waktu pengumpulan.

## 8. Struktur Repositori

```
.
├── docs/
│   └── screenshots/        Tangkapan layar antarmuka & mode permainan (01..05)
├── hw/                     Hardware (VHDL)
│   ├── core/               rv_pkg, alu, regfile, rv32i_core
│   ├── mem/                main_mem (32 KB), fb_mem, program_init (otomatis)
│   ├── periph/             vga_fb, ps2_rx, key_state, seg7_hex, cycle_timer
│   ├── top/                soc (bus MMIO), top_basys3, basys3.xdc
│   ├── sim/                tb_soc, tb_cycle_timer
│   └── vivado/             create_project.tcl, build_bitstream.tcl
├── sw/                     Software (C)
│   ├── common/             hal.h, keys.h, gfx.c, font*.h, libmini.c, crt0.S, link.ld
│   ├── hal_rv.c · hal_pc.c HAL FPGA (MMIO) dan HAL laptop (SDL2)
│   ├── demo/ · selftest/   demo bawaan dan uji instruksi prosesor
│   ├── timer_test/         timer_test.c (uji periferal cycle_timer)
│   └── game/               game.c (Snake Arcade: Evolution)
├── tools/                  bin2vhd.py, ppm2png.py, gen_font.py, apply_timer_patch.py
├── release/                bitstream dan laporan Vivado
├── Makefile
└── *.md                    PANDUAN_TIMER, SNAKE_PROJECT_NOTES, SNAKE_EVOLUTION_CHANGELOG, OPTIMIZATION_V6_1_1
```

## 9. Referensi HAL

| Fungsi | Keterangan |
| --- | --- |
| `hal_init()` | Panggil sekali di awal `main()` |
| `wait_vsync()` | Tunggu frame berikutnya (60 FPS) dan perbarui status tombol |
| `frame_count()`, `rand16()` | Penghitung frame; angka acak 0–65535 |
| `cycle_reset()`, `cycle_count()` | Kosongkan & baca penghitung siklus clock 32-bit (`0x2000_0020`) |
| `fb_clear`, `fb_pixel`, `fb_get` | Layar dan piksel |
| `fb_rect`, `fb_frame`, `fb_sprite` | Kotak terisi, garis tepi, gambar 1 bit |
| `fb_text`, `fb_text_big`, `fb_text_width` | Teks dan pengukuran lebar |
| `fb_number`, `fb_hex` | Angka desimal / heksa |
| `key_down(k)`, `key_pressed(k)` | Tombol ditahan / baru ditekan |
| `key_last_event()` | Event keyboard terakhir |
| `score_show(a,b)`, `led_set`, `sw_read`, `seg7_hex` | 7-segment, LED, sakelar |

Aturan pemrograman: tanpa `printf`/`malloc`; RV32I tanpa kali/bagi (dihitung software oleh `libmini.c`, gunakan geser bila bisa); jangan `fb_clear()` tiap frame; program + data maksimum sekitar 28 KB.

## 10. Pemecahan Masalah

| Gejala | Penyebab / Solusi |
| --- | --- |
| Layar hitam, LED15 mati | `SW15` masih di atas (reset). Turunkan ke bawah. |
| LED15 menyala | Instruksi tak dikenal. Pastikan `MARCH=rv32i`. |
| Monitor "No signal" | Periksa kabel VGA; coba monitor lain. |
| Keyboard tidak terbaca di board | Keyboard tidak kompatibel dengan chip USB→PS/2 Basys 3. Tekan `F1` dan lihat 7-segment; bila tidak berubah, ganti keyboard (yang sederhana/lama lebih mudah). Tombol board tetap bisa dipakai. |
| `riscv-none-elf-gcc: command not found` | Folder `bin` xPack belum masuk `PATH`. |
| `sdl2-config: command not found` | Windows: pakai **MSYS2 UCRT64**. Linux: `sudo apt install libsdl2-dev`. |
| `SDL_ttf.h` tidak ditemukan / `undefined reference to TTF_*` | Pasang SDL2_ttf (`pacman -S --needed mingw-w64-ucrt-x86_64-SDL2_ttf` atau `libsdl2-ttf-dev`), lalu `make clean` dan build ulang. |
| Program terlalu besar | Kurangi data/array besar (batas sekitar 28 KB). |

## 11. Sumber, Atribusi, dan Alat Bantu

Sesuai ketentuan jobsheet, seluruh sumber kode, aset, dan alat bantu disebutkan sebagai berikut:

| Komponen | Sumber |
| --- | --- |
| SoC RV32I, VHDL periferal, HAL, perkakas (`tools/`), `Makefile`, skrip Vivado, `demo`, `selftest`, paket dasar `cycle_timer` | **RV32 Game Kit** dari dosen pengampu (Faris Yusuf Baktiar, M.Cs.) |
| `sw/game/game.c` (game Snake), pengembangan antarmuka, dan integrasi periferal timer | Dikembangkan oleh Kelompok 01 |
| Pustaka SDL2 dan SDL2_ttf (versi PC) | Open source, [libsdl.org](https://www.libsdl.org/) |
| Font TrueType (Segoe UI, fallback Arial/Tahoma) | Font sistem Windows, tidak disertakan di repositori |
| Font raster `sw/common/font_sans.h` | Aset glyph sans-serif terkompresi (2-bit coverage, tinggi 8 px) untuk framebuffer 160×120 |
| Alat bantu AI | Digunakan untuk membantu penyusunan kerangka kode game, optimasi aritmetika bebas perkalian, serta penyusunan dokumentasi README dan laporan; seluruh hasil diverifikasi melalui kompilasi `riscv-none-elf-gcc`, simulasi, dan pengujian langsung pada FPGA Basys 3 |
| Kode/aset dari internet lainnya | Tidak ada |

## 12. Referensi

- S. Harris & D. Harris, *Digital Design and Computer Architecture: RISC-V Edition*, Morgan Kaufmann, 2021 (Bab 6, 7, 9).
- S. Harris & D. Harris, *Digital Design and Computer Architecture: ARM Edition*, Morgan Kaufmann, 2015.
- F. Bruno, *FPGA Programming for Beginners*, Packt, 2021 (Bab 9 VGA, Bab 10 keyboard PS/2).
- Digilent, *Basys 3 Reference Manual*. https://digilent.com/reference/programmable-logic/basys-3/reference-manual
- xPack Project, *GNU RISC-V Embedded GCC*. https://xpack-dev-tools.github.io/riscv-none-elf-gcc-xpack/
- Compiler Explorer. https://godbolt.org