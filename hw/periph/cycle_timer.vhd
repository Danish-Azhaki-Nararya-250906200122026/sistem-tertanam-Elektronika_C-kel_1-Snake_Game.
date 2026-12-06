-- =============================================================================
-- cycle_timer.vhd -- Periferal timer: penghitung siklus clock 32 bit
--
-- Tugas hardware: "Periferal timer" (Jobsheet Langkah 7).
--   * Naik 1 setiap siklus clock (25 MHz -> 1 hitungan = 40 ns).
--   * Dibaca CPU lewat MMIO di 0x2000_0020 (lw).
--   * Menulis alamat yang sama (sw, nilai bebas) mengosongkan penghitung ke 0.
--   * Meluap (wrap-around) setelah 2^32 siklus = sekitar 171,8 detik.
--
-- Pemakaian di C:   cycle_reset();  ...kode...  n = cycle_count();
-- =============================================================================
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity cycle_timer is
  port (
    clk   : in  std_logic;
    rst   : in  std_logic;
    clear : in  std_logic;                        -- 1 siklus = kosongkan penghitung
    count : out std_logic_vector(31 downto 0)
  );
end entity cycle_timer;

architecture rtl of cycle_timer is
  signal cnt : unsigned(31 downto 0) := (others => '0');
begin
  process (clk)
  begin
    if rising_edge(clk) then
      if rst = '1' or clear = '1' then
        cnt <= (others => '0');
      else
        cnt <= cnt + 1;
      end if;
    end if;
  end process;

  count <= std_logic_vector(cnt);
end architecture rtl;
