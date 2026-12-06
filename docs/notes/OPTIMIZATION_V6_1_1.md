# Snake Arcade Evolution V6.1.1 — Catatan Optimasi Gerakan

## Ringkasan perubahan

Versi ini menambahkan interpolasi posisi piksel untuk ular di antara dua langkah logis pada grid. Refresh tetap mengikuti loop 60 FPS yang sudah digunakan proyek. Dengan demikian, posisi kepala dan badan dapat berubah beberapa piksel pada setiap frame, sementara aturan tabrakan, arah, pertumbuhan, skor, level, spawn makanan, dan Wrap Mode tetap dihitung menggunakan koordinat grid yang sama.

Renderer menyimpan posisi piksel ular yang digambar pada frame sebelumnya. Pada saat gambar berubah, area lama dipulihkan ke pola checkerboard, makanan digambar kembali, lalu badan dan kepala ular digambar pada posisi interpolasi. Warna badan disimpan per slot ring-buffer agar pola warna tidak berkedip ketika ular bergerak. Jika pembulatan posisi menghasilkan koordinat piksel yang sama dengan frame sebelumnya, renderer melewati penulisan framebuffer yang tidak diperlukan. Perpindahan dari satu sisi arena ke sisi lain pada Wrap Mode tetap dilakukan secara langsung.

## File yang berubah

- `sw/game/game.c`: menambahkan state interpolasi, penyimpanan posisi render, pemulihan area lokal, dan rendering ular per frame.
- `README.md`: menjelaskan perilaku gerak V6.1.1.
- `SNAKE_PROJECT_NOTES.md`: memperbarui catatan render dan batas resolusi.
- `SNAKE_EVOLUTION_CHANGELOG.md`: mencatat perubahan versi.

Tidak ada perubahan pada source hardware VHDL atau pemetaan pin Basys 3.

## Pemeriksaan yang sudah dilakukan

1. Pemeriksaan sintaks host untuk `game.c` dan `gfx.c` menggunakan GCC dengan `-O2 -Wall -Wextra`: lulus.
2. Uji interpolasi untuk interval 8, 7, 6, 5, 4, dan 3 frame; diuji ke empat arah serta perpindahan Wrap Mode: lulus.
3. Uji loop game selama 100 frame menggunakan HAL tiruan: tidak crash; 72.398 operasi tulis piksel terhitung pada framebuffer tiruan.
4. Kompilasi dan link freestanding target RV32I menggunakan Clang/LLD serta linker script proyek: lulus.

Ukuran section hasil link pemeriksaan RV32I Clang/LLD: `.text` 11.304 byte, `.rodata` 2.468 byte, `.data` 8 byte, dan `.bss` 6.148 byte. Total alokasi section sekitar 19.928 byte dari RAM 32 KB. Angka ini berasal dari pemeriksaan silang Clang/LLD, bukan hasil compiler xPack GCC yang digunakan pada MSYS2.

## Pengujian yang masih perlu dilakukan di komputer dan board

Pemeriksaan di atas belum menggantikan pengujian runtime dengan SDL2 pada Windows, build resmi menggunakan `riscv-none-elf-gcc` di MSYS2 UCRT64, sintesis/implementasi Vivado, maupun pengujian fisik pada Basys 3. Jalankan tes tersebut sebelum menganggap optimasi sudah tervalidasi di board.

## Cara uji pada Windows

Buka terminal **MSYS2 UCRT64** di folder `rv32-game-kit`.

### 1. Uji versi PC

```bash
make clean
make pc APP=game
```

Coba Classic, Challenge, Wrap, belok ke empat arah, Pause/Resume, Special Food, dan Game Over. Periksa apakah gerakan tampak lebih halus dan tidak ada jejak gambar pada posisi ular sebelumnya.

### 2. Build program RISC-V

```bash
make rv APP=game
```

Perintah ini memperbarui `hw/mem/program_init.vhd` untuk game versi terbaru.

### 3. Build Bitstream di Vivado 2026.1

Buka project yang dibuat dari folder V6.1.1. Jika belum pernah dibuat, dari Tcl Console Vivado jalankan sekali:

```tcl
cd C:/lokasi/rv32-game-kit
source hw/vivado/create_project.tcl
```

Setelah `make rv APP=game` berhasil, jalankan:

```tcl
source hw/vivado/build_bitstream.tcl
```

Script menghasilkan `release/rv32_game.bit`, `release/utilization.txt`, dan `release/timing_summary.txt`. Lalu program Bitstream ke Basys 3 melalui Hardware Manager dan uji gerakan ular.

**Catatan:** framebuffer Basys 3 tetap 160 × 120 piksel RGB332. Interpolasi membuat gerakan lebih halus, tetapi tidak menambah resolusi detail grafis.
