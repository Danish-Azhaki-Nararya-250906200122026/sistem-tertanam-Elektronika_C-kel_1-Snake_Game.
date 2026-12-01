# Changelog — Snake Arcade: Evolution

## Versi pengembangan fitur pertama

- Main Menu ditingkatkan dengan pemilih tiga mode: Classic, Challenge, dan Wrap.
- Pause/resume melalui tombol P; Esc kembali ke Main Menu.
- Level System: naik satu level setiap 5 poin, kecepatan bertambah sampai level 6.
- Challenge Mode menghasilkan 12 obstacle yang tersebar di arena; tabrakan berakhir Game Over.
- Special Food memiliki peluang spawn 1/4 setelah makanan biasa dimakan, bertahan 300 frame, memberi 5 poin, dan menambah panjang ular.
- High Score dipertahankan di RAM selama sesi program aktif.
- Game Over menampilkan skor akhir, best score, dan pilihan restart/menu.
- Wrap Mode membawa ular ke sisi arena yang berlawanan.
- Makefile PC diperbaiki: flag `-Dmain=SDL_main` dari `sdl2-config` difilter karena HAL PC sudah memakai `SDL_MAIN_HANDLED`.

## Kontrol

- Panah / WASD: bergerak.
- Enter / Space: mulai atau main lagi.
- P: pause / lanjut.
- Esc: kembali ke menu dari permainan atau Game Over.
- Panah kiri/kanan atau A/D pada Main Menu: ganti mode.

## Status uji

Pemeriksaan sintaks host dan RV32I, link awal dengan Clang/LLD, dan uji logika memakai HAL tiruan lulus. Versi fitur terbaru masih perlu dijalankan pengguna melalui SDL2, lalu dibangun dengan xPack RISC-V GCC dan diuji di FPGA Basys 3.


## Revisi visual V3 (berdasarkan uji video V2)

- Menambahkan fullscreen desktop melalui F11 dan Alt+Enter pada HAL PC.
- Mempertahankan rasio framebuffer 160x120 (4:3) dengan integer scaling agar pixel-art tidak melebar atau blur.
- Memperbesar jendela awal menjadi 800x600 dan mengaktifkan resize.
- Mengurangi kontras pola checkerboard arena agar gameplay tidak terlalu ramai.
- Merapikan tata letak Main Menu, panel mode, petunjuk, HUD, Pause, dan Game Over.
- Kontrol gameplay dan aturan mode tidak diubah dalam revisi visual ini.

## Cara uji V3

- Jalankan `make clean && make pc APP=game` dari MSYS2 UCRT64.
- Tekan F11 atau Alt+Enter untuk fullscreen/windowed.
- Uji pemilihan mode, mulai permainan, kontrol, pause/resume, dan Game Over.
- Pastikan rasio arena tidak terdistorsi saat fullscreen.


Catatan validasi pengembang: source `game.c` dan `gfx.c` lolos pemeriksaan sintaks GCC; `hal_pc.c` lolos pemeriksaan sintaks terhadap API SDL2; build freestanding RV32I berhasil di-link dengan Clang/LLD. Ukuran hasil link pengujian: text 10,532 byte, data 8 byte, BSS 2,544 byte. Build melalui xPack GCC dan uji runtime fullscreen SDL2 tetap perlu diverifikasi di laptop pengguna.


## Revisi tipografi V4

- Mengganti teks PC dari bitmap 3x5 menjadi font TrueType sans-serif melalui SDL2_ttf.
- Versi PC menggunakan Segoe UI Windows, dengan fallback Arial/Tahoma, dan menggambar teks pada resolusi jendela agar hasilnya halus, bukan diperbesar dari glyph kecil.
- Pengukuran lebar teks pada PC memakai metrik TrueType sehingga teks menu tetap terpusat.
- Versi FPGA memakai font sans-serif raster 8 px yang tertanam (`sw/common/font_sans.h`) agar tetap kompatibel dengan framebuffer RGB332 160x120 dan tidak membutuhkan SDL_ttf di board.
- Tidak ada perubahan pada aturan permainan, pemilihan mode, kontrol ular, atau fitur gameplay.
- Build PC kini memerlukan paket `mingw-w64-ucrt-x86_64-SDL2_ttf`.


## Validasi font V4

- `gfx.c`, `game.c`, dan HAL PC lolos pemeriksaan sintaks GCC `-Wall -Wextra -Werror` menggunakan stub API SDL2/SDL2_ttf. Link dan uji runtime SDL2_ttf tetap perlu dilakukan pada PC pengguna setelah paket SDL2_ttf dipasang.
- Target RV32I lolos build/link pemeriksaan dengan Clang/LLD dan linker script kit: `.text` 12.772 byte, `.data` 8 byte, `.bss` 2.544 byte. Ini bukan pengganti build resmi dengan xPack GCC.
- Aturan permainan, mode, gerak, kontrol, obstacle, special food, dan skor tidak diubah pada revisi font ini.

## Revisi tata letak V5

- Memperbaiki susunan Main Menu: header, judul, subtitle, panel mode, petunjuk kontrol, dan tombol mulai kini berada pada baris terpisah.
- Menata ulang HUD menjadi tiga kelompok SCORE, BEST, dan LVL dengan pemisah yang jelas.
- Menambah tinggi area HUD dari 8 px menjadi 12 px agar teks tidak bertabrakan dengan bingkai arena; area bermain bergeser turun satu sel.
- Memperbaiki posisi judul, skor, tombol, dan nama mode pada Pause/Game Over agar seluruh teks tetap berada di dalam panel.
- Mengatur ukuran dasar TrueType PC menjadi 8 px logis agar sejalan dengan tinggi font sans-serif raster FPGA. Font PC tetap Segoe UI dengan fallback Arial/Tahoma.
- Tidak mengubah kontrol, aturan gerak, mode Classic/Challenge/Wrap, obstacle, special food, level, high score, atau logika tabrakan.

## Validasi V5

- Pemeriksaan sintaks host untuk `game.c`, `gfx.c`, dan `hal_pc.c` dengan GCC `-Wall -Wextra -Werror`: lulus menggunakan stub deklarasi SDL2/SDL2_ttf.
- Build/link freestanding RV32I dengan Clang/LLD: lulus; hasil pengukuran ELF `.text` 12.500 byte, `.data` 8 byte, `.bss` 2.544 byte. Ini merupakan pemeriksaan silang, bukan pengganti build resmi dengan xPack RISC-V GCC.
- Preview tata letak dibuat untuk Main Menu, HUD, Pause, dan Game Over. Runtime SDL2_ttf pada Windows pengguna tetap perlu diuji setelah ZIP V5 dijalankan.


## Revisi Keyboard Input Monitor V6

- F1 mengalihkan tampilan 7-segment antara skor Snake dan kode event keyboard terakhir.
- Mode diagnostik dapat diaktifkan dari Main Menu, Gameplay, Pause, maupun Game Over tanpa mengubah mekanisme permainan.
- 7-segment menampilkan 10 bit terbawah KEYEVT: bit 9 = release, bit 8 = extended, bit 7:0 = scancode.
- HAL PC kini mencatat event key-down dan key-up supaya perilaku diagnostik pada laptop sesuai dengan format `key_state.vhd` di FPGA.
- Hardware VHDL tidak diubah karena KEYEVT, KEYS, dan SEG7 sudah tersedia pada SoC.


## Revisi V6.1 — 7-segment hanya pada Basys 3

- Menghapus nilai 7-segment dari judul jendela PC.
- Implementasi HAL PC `seg7_hex()` menjadi no-op agar simulasi di laptop tidak menampilkan scancode atau nilai skor pada judul/jendela.
- Implementasi HAL RISC-V tidak diubah: `seg7_hex()` tetap menulis ke register MMIO SEG7, sehingga F1 menampilkan KEYEVT[9:0] pada 7-segment fisik Basys 3 dan F1 berikutnya kembali ke tampilan skor.
- Tidak mengubah logika game, input, mode, atau hardware VHDL.

## V6.1.1 — Optimasi animasi gerak FPGA (30 November 2026)

- Menambahkan interpolasi posisi piksel ular di antara dua langkah grid, disinkronkan dengan frame VGA 60 Hz.
- Aturan gerak, tabrakan, pertumbuhan, skor, level, dan interval permainan tetap dihitung pada grid seperti sebelumnya.
- Menggambar ulang hanya area segmen ular yang berubah; latar checkerboard serta makanan dipulihkan sebelum ular digambar kembali.
- Menyimpan posisi gambar frame sebelumnya agar tidak perlu membersihkan seluruh framebuffer pada setiap frame.
- Menyimpan warna badan per slot ring-buffer agar pola warna tetap stabil dan tidak berkedip saat ular bergerak.
- Melewati penulisan framebuffer jika posisi piksel ular tidak berubah pada frame berikutnya.
- Perpindahan lintas tepi pada Wrap Mode tetap berpindah langsung ke sisi seberang, tidak diinterpolasi melintasi arena.
- Menyetel ulang animasi saat memulai atau melanjutkan permainan agar posisi ular kembali konsisten dengan grid.

Catatan pengujian: source diuji dengan pemeriksaan sintaks C host dan kompilasi/link RV32I menggunakan Clang/LLD. Build resmi menggunakan toolchain xPack pada MSYS2 UCRT64 dan pengujian visual pada Basys 3 tetap harus dilakukan di perangkat pengguna.
