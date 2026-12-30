library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

entity tb_watchdog_core is
end tb_watchdog_core;

architecture Behavioral of tb_watchdog_core is
    constant CLK_PERIOD : time := 10 ns; -- 100 MHz

    signal clk           : std_logic := '0';
    signal reset_n       : std_logic := '0';
    signal en            : std_logic := '0';
    signal mode          : std_logic := '0';
    signal load_val      : std_logic_vector(31 downto 0) := (others => '0');
    signal kick_pulse    : std_logic := '0';
    signal irq_clr_pulse : std_logic := '0';
    signal current_cnt   : std_logic_vector(31 downto 0);
    signal timeout_flag  : std_logic;
    signal wdt_irq       : std_logic;
    signal wdt_rst_out   : std_logic;
begin
    uut : entity work.watchdog_core
        port map (
            clk           => clk,
            reset_n       => reset_n,
            en            => en,
            mode          => mode,
            load_val      => load_val,
            kick_pulse    => kick_pulse,
            irq_clr_pulse => irq_clr_pulse,
            current_cnt   => current_cnt,
            timeout_flag  => timeout_flag,
            wdt_irq       => wdt_irq,
            wdt_rst_out   => wdt_rst_out
        );

    -- Tao xung clock 100 MHz
    clk_process : process
    begin
        clk <= '0'; wait for CLK_PERIOD / 2;
        clk <= '1'; wait for CLK_PERIOD / 2;
    end process;

    -- Kich ban kiem thu
    stim_proc : process
    begin
        -- 1. Reset he thong
        reset_n  <= '0';
        load_val <= std_logic_vector(to_unsigned(10, 32)); -- Dem 10 chu ky
        wait for 50 ns;
        reset_n  <= '1';
        wait for 20 ns;

        -- 2. CASE 1: Che do IRQ, co KICK dung han
        mode <= '0';
        en   <= '1';
        wait for 60 ns; -- Da dem giam 6 chu ky (con 4)
        kick_pulse <= '1'; wait for CLK_PERIOD;
        kick_pulse <= '0';
        wait for 50 ns; -- Kiem tra bo dem nap lai ve 10 va giam tiep

        -- 3. CASE 2: Ngung KICK -> Qua han phat IRQ
        wait for 100 ns; -- Cho dem ve 0 -> wdt_irq len 1
        irq_clr_pulse <= '1'; wait for CLK_PERIOD;
        irq_clr_pulse <= '0'; -- Xoa co ngat -> wdt_irq ve 0
        wait for 30 ns;

        -- 4. CASE 3: Chuyen sang che do Reset -> Ngung KICK
        en   <= '0';
        mode <= '1';
        wait for 20 ns;
        en   <= '1';
        wait for 300 ns; -- Cho dem ve 0 -> wdt_rst_out len 1 trong 16 chu ky (160 ns)

        wait;
    end process;
end Behavioral;