#!/usr/bin/env python3
"""Terapkan tugas hardware 'Periferal timer' ke rv32-game-kit.

Jalankan dari folder root kit:   python3 tools/apply_timer_patch.py
Aman dijalankan dua kali (idempoten) dan tahan CRLF/LF. Berkas asli dicadangkan *.orig.
"""
import os, sys

def edit(path, pairs):
    with open(path, "rb") as f:
        raw = f.read().decode("utf-8")
    crlf = "\r\n" in raw
    text = raw.replace("\r\n", "\n")
    changed = False
    for marker, old, new in pairs:
        if marker in text:
            print(f"  [lewati] {path}: sudah ada ({marker})")
            continue
        if old not in text:
            sys.exit(f"GAGAL: potongan kode tidak ditemukan di {path}:\n{old}")
        text = text.replace(old, new, 1)
        changed = True
        print(f"  [ubah]   {path}: {marker}")
    if changed:
        if not os.path.exists(path + ".orig"):
            with open(path + ".orig", "wb") as f:
                f.write(raw.encode("utf-8"))
        if crlf:
            text = text.replace("\n", "\r\n")
        with open(path, "wb") as f:
            f.write(text.encode("utf-8"))

# ---- soc.vhd ---------------------------------------------------------------
edit("hw/top/soc.vhd", [
 ("CYCLE  (baca/tulis)",
  "--   [PENGEMBANGAN] periferal baru: gunakan alamat 0x2000_0020 ke atas\n",
  "--   0x2000_0020  CYCLE  (baca/tulis) penghitung siklus clock 32 bit; tulis = kosongkan\n"
  "--   [PENGEMBANGAN] periferal baru lain: gunakan alamat 0x2000_0024 ke atas\n"),
 ("signal timer_cnt",
  "  signal kevt : std_logic_vector(31 downto 0);\nbegin\n",
  "  signal kevt : std_logic_vector(31 downto 0);\n"
  "  signal timer_cnt : std_logic_vector(31 downto 0);\n"
  "  signal timer_clr : std_logic;\n"
  "begin\n"),
 ("when \"001000\" => io_dout <= timer_cnt",
  "          when \"000110\" => io_dout <= kevt;                           -- 0x018\n",
  "          when \"000110\" => io_dout <= kevt;                           -- 0x018\n"
  "          when \"001000\" => io_dout <= timer_cnt;                      -- 0x020 CYCLE\n"),
 ("u_timer : entity work.cycle_timer",
  "  led      <= led_reg;\n",
  "  -- Timer siklus: menulis ke 0x2000_0020 mengosongkan penghitung\n"
  "  timer_clr <= '1' when sel_io = '1' and d_we /= \"0000\" and\n"
  "                        d_addr(11 downto 2) = \"0000001000\" else '0';\n\n"
  "  u_timer : entity work.cycle_timer\n"
  "    port map (clk => clk, rst => rst, clear => timer_clr, count => timer_cnt);\n\n"
  "  led      <= led_reg;\n"),
])

# ---- HAL -------------------------------------------------------------------
edit("sw/common/hal.h", [
 ("cycle_count",
  "uint16_t rand16(void);",
  "uint16_t rand16(void);\n"
  "uint32_t cycle_count(void);       /* penghitung siklus clock 25 MHz (timer hardware) */\n"
  "void     cycle_reset(void);       /* kosongkan penghitung siklus                    */"),
])
edit("sw/hal_rv.c", [
 ("REG_CYCLE",
  "#define REG_KEYEVT IO(0x018)\n",
  "#define REG_KEYEVT IO(0x018)\n#define REG_CYCLE  IO(0x020)   /* timer siklus: baca = hitungan, tulis = kosongkan */\n"),
 ("cycle_count(void)",
  "uint32_t frame_count(void) { return REG_FRAME; }\n",
  "uint32_t frame_count(void) { return REG_FRAME; }\n"
  "uint32_t cycle_count(void) { return REG_CYCLE; }\n"
  "void     cycle_reset(void) { REG_CYCLE = 0; }\n"),
])
edit("sw/hal_pc.c", [
 ("cycle_count(void)",
  "uint32_t frame_count(void) { return frames; }\n",
  "uint32_t frame_count(void) { return frames; }\n\n"
  "/* Timer di PC: perkiraan siklus pada 25 MHz dari jam resolusi tinggi (bukan CPU RISC-V). */\n"
  "static uint64_t cycle_t0;\n"
  "uint32_t cycle_count(void)\n{\n"
  "    double s = (double)(SDL_GetPerformanceCounter() - cycle_t0) / (double)SDL_GetPerformanceFrequency();\n"
  "    return (uint32_t)(uint64_t)(s * 25000000.0);\n}\n"
  "void cycle_reset(void) { cycle_t0 = SDL_GetPerformanceCounter(); }\n"),
])

# ---- Makefile & Vivado ---------------------------------------------------------
edit("Makefile", [
 ("periph/cycle_timer.vhd",
  "hw/periph/vga_fb.vhd hw/periph/ps2_rx.vhd hw/periph/key_state.vhd \\\n",
  "hw/periph/vga_fb.vhd hw/periph/ps2_rx.vhd hw/periph/key_state.vhd \\\n          hw/periph/cycle_timer.vhd \\\n"),
 ("simtimer",
  "# ---------------------------------------------------------------------------\n$(BUILD):\n",
  "# Testbench self-checking periferal timer (cukup tulis TESTBENCH LULUS)\n"
  ".PHONY: simtimer\nsimtimer: | $(BUILD)\n"
  "\tcd $(BUILD) && $(GHDL) -a --std=93c ../hw/periph/cycle_timer.vhd ../hw/sim/tb_cycle_timer.vhd\n"
  "\tcd $(BUILD) && $(GHDL) -e --std=93c tb_cycle_timer\n"
  "\tcd $(BUILD) && $(GHDL) -r --std=93c tb_cycle_timer\n\n"
  "# ---------------------------------------------------------------------------\n$(BUILD):\n"),
])
edit("hw/vivado/create_project.tcl", [
 ("tb_cycle_timer",
  "add_files -fileset sim_1 -norecurse $root/hw/sim/tb_soc.vhd\n",
  "add_files -fileset sim_1 -norecurse $root/hw/sim/tb_soc.vhd\n"
  "add_files -fileset sim_1 -norecurse $root/hw/sim/tb_cycle_timer.vhd\n"),
])
print("\nSelesai. Berikutnya: make simtimer ; make pc APP=timer_test ; make rv APP=timer_test")
