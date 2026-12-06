# Paket Tugas Hardware: Periferal Timer (cycle_timer)

Isi paket
- `hw/periph/cycle_timer.vhd`   periferal baru: penghitung siklus clock 32 bit
- `hw/sim/tb_cycle_timer.vhd`   testbench self-checking (5 pengujian)
- `sw/timer_test/timer_test.c`  program uji: ukur siklus 1 frame, 1000 add, 100 mul
- `tools/apply_timer_patch.py`  mengedit soc.vhd, hal.h, hal_rv.c, hal_pc.c, Makefile, create_project.tcl
- `.gitattributes`              mengatasi noise CRLF/LF di git diff

## Cara pakai (dari root rv32-game-kit, terminal MSYS2 UCRT64)
1. Salin isi paket ke root kit (folder `hw`, `sw`, `tools` bergabung), lalu:
   `python3 tools/apply_timer_patch.py`
2. Simulasi testbench: `make simtimer`  -> harus muncul "TESTBENCH LULUS: cycle_timer (5 pengujian)".
   (Atau di Vivado: set `tb_cycle_timer` sebagai top simulasi, Run Behavioral Simulation.)
3. Uji di laptop: `make pc APP=timer_test` (angka hanya perkiraan).
4. Uji di board: `make rv APP=timer_test`, di Vivado `source hw/vivado/build_bitstream.tcl`,
   program board. Harapan: "1 FRAME" sekitar 420000 siklus (800 x 525 piksel clock).
5. Kembalikan game: `make rv APP=game`, bangun ulang bitstream, commit `release/`.
6. Line ending: salin `.gitattributes`, lalu `git add --renormalize .` dan commit.

## Peta MMIO
| Alamat | Akses | Fungsi |
| --- | --- | --- |
| 0x2000_0020 | baca | jumlah siklus clock (25 MHz, 1 hitungan = 40 ns) |
| 0x2000_0020 | tulis | nilai apa saja = kosongkan penghitung ke 0 |

## Mengukur game (sementara, jangan di-commit)
Ganti loop `main()` di `sw/game/game.c`:

    static uint32_t t_upd_max, t_drw_max;
    for (;;) {
        wait_vsync();
        game_input(&game);
        cycle_reset();   game_update(&game);
        uint32_t u = cycle_count();
        cycle_reset();   game_draw(&game);
        uint32_t d = cycle_count();
        if (u > t_upd_max) t_upd_max = u;
        if (d > t_drw_max) t_drw_max = d;
        update_board_io(&game);
    }

Tampilkan `t_upd_max` / `t_drw_max` lewat debugger-sederhana: misalnya `seg7_hex((uint16_t)(t_upd_max >> 4))`
atau `fb_number`. Anggaran 1 frame sekitar 420000 siklus; bila update + draw mendekati itu, gerak patah-patah.
Masukkan tabel ukur (rata-rata/maks per fungsi) ke laporan sebagai "Tabel hasil pengukuran".

## Bahan laporan (bab Implementasi RISC-V)
- Rancangan: counter 32 bit, clear sinkron lewat tulis MMIO, baca latensi 1 siklus seperti periferal lain.
- Potongan VHDL: `cycle_timer.vhd` dan decoder di `soc.vhd` (alamat `"001000"` = 0x20).
- Hasil testbench: tangkapan layar "TESTBENCH LULUS".
- Bukti board: foto/tangkapan layar `timer_test` dengan angka siklus.
- Isi tabel README bagian 5: tugas = Periferal timer; file = `soc.vhd`, `cycle_timer.vhd`, `hal*.{h,c}`.

## Catatan kejujuran
Paket ini belum disimulasikan di sini (GHDL dan Vivado tidak tersedia di lingkungan saya);
sintaks C sudah dicek, VHDL belum. Jalankan `make simtimer` dulu dan perbaiki bila ada error.
