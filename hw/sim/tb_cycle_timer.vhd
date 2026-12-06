-- =============================================================================
-- tb_cycle_timer.vhd -- Testbench self-checking untuk cycle_timer
--
-- Menguji: (1) nilai awal 0 saat reset, (2) naik tepat 1 per siklus,
--          (3) clear mengosongkan, (4) reset menimpa penghitungan,
--          (5) clear di tengah hitungan lalu lanjut menghitung dari 0.
-- Hasil: laporan "TESTBENCH LULUS" atau assertion failure.
--
-- GHDL:   make simtimer
-- Vivado: set tb_cycle_timer sebagai top simulation, Run Behavioral Simulation.
-- =============================================================================
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity tb_cycle_timer is
end entity tb_cycle_timer;

architecture sim of tb_cycle_timer is
  constant TCLK : time := 40 ns;                 -- 25 MHz
  signal clk   : std_logic := '0';
  signal rst   : std_logic := '1';
  signal clear : std_logic := '0';
  signal count : std_logic_vector(31 downto 0);
  signal done  : boolean := false;
begin
  clk <= not clk after TCLK / 2 when not done;

  dut : entity work.cycle_timer
    port map (clk => clk, rst => rst, clear => clear, count => count);

  stim : process
    procedure tick(n : natural) is
    begin
      for i in 1 to n loop
        wait until rising_edge(clk);
      end loop;
      wait for 1 ns;                              -- beri waktu sinyal settle
    end procedure;
  begin
    -- (1) saat reset: tetap 0
    tick(3);
    assert unsigned(count) = 0
      report "GAGAL: count tidak 0 saat reset" severity failure;

    -- lepas reset; 100 siklus kemudian count = 100
    rst <= '0';
    tick(100);
    assert unsigned(count) = 100
      report "GAGAL: setelah 100 siklus count = " &
             integer'image(to_integer(unsigned(count))) severity failure;

    -- (2) naik tepat 1 per siklus
    tick(1);
    assert unsigned(count) = 101
      report "GAGAL: count tidak naik 1 per siklus" severity failure;

    -- (3) clear 1 siklus -> 0, lalu menghitung lagi
    clear <= '1';
    tick(1);
    clear <= '0';
    assert unsigned(count) = 0
      report "GAGAL: clear tidak mengosongkan count" severity failure;
    tick(50);
    assert unsigned(count) = 50
      report "GAGAL: count tidak lanjut dari 0 setelah clear" severity failure;

    -- (4) reset menimpa penghitungan
    rst <= '1';
    tick(2);
    assert unsigned(count) = 0
      report "GAGAL: reset tidak mengosongkan count" severity failure;
    rst <= '0';

    -- (5) clear di tengah hitungan lalu lanjut
    tick(20);
    clear <= '1';
    tick(1);
    clear <= '0';
    tick(7);
    assert unsigned(count) = 7
      report "GAGAL: hitungan setelah clear kedua = " &
             integer'image(to_integer(unsigned(count))) severity failure;

    report "TESTBENCH LULUS: cycle_timer (5 pengujian)" severity note;
    done <= true;
    wait;
  end process;
end architecture sim;
