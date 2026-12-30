library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

entity watchdog_core is
    Port (
        clk           : in  std_logic;
        reset_n       : in  std_logic;
        en            : in  std_logic;                      -- 1: Bat WDT, 0: Tat
        mode          : in  std_logic;                      -- 0: Phat ngat IRQ, 1: Phat Reset
        load_val      : in  std_logic_vector(31 downto 0);  -- Gia tri nap dem nguoc
        kick_pulse    : in  std_logic;                      -- Xung 1 clock nap lai bo dem
        irq_clr_pulse : in  std_logic;                      -- Xung 1 clock xoa co timeout/IRQ
        current_cnt   : out std_logic_vector(31 downto 0);  -- Gia tri dem hien tai
        timeout_flag  : out std_logic;                      -- Co bao da qua han
        wdt_irq       : out std_logic;                      -- Tin hieu ngat (muc cao)
        wdt_rst_out   : out std_logic                       -- Xung reset 16 clock (muc cao)
    );
end watchdog_core;

architecture Behavioral of watchdog_core is
    signal cnt_reg     : unsigned(31 downto 0) := (others => '0');
    signal timeout_reg : std_logic := '0';
    signal irq_reg     : std_logic := '0';
    signal rst_cnt     : unsigned(4 downto 0) := (others => '0');
begin
    process(clk)
    begin
        if rising_edge(clk) then
            if reset_n = '0' then
                cnt_reg     <= (others => '0');
                timeout_reg <= '0';
                irq_reg     <= '0';
                rst_cnt     <= (others => '0');
            else
                -- Duy tri xung reset du 16 chu ky clock
                if rst_cnt > 0 then
                    rst_cnt <= rst_cnt - 1;
                end if;

                -- Xoa co timeout va ngat khi phan mem ghi IRQ_CLR
                if irq_clr_pulse = '1' then
                    timeout_reg <= '0';
                    irq_reg     <= '0';
                end if;

                if en = '0' then
                    -- Khi tat WDT: nap san load_val de tranh timeout gia ngay luc vua bat
                    cnt_reg <= unsigned(load_val);
                    irq_reg <= '0';
                else
                    if kick_pulse = '1' then
                        cnt_reg <= unsigned(load_val);
                    elsif cnt_reg > 1 then
                        cnt_reg <= cnt_reg - 1;
                    elsif cnt_reg = 1 then
                        cnt_reg     <= (others => '0');
                        timeout_reg <= '1';
                        if mode = '0' then
                            irq_reg <= '1';
                        else
                            rst_cnt <= to_unsigned(16, 5);
                        end if;
                    end if;
                end if;
            end if;
        end if;
    end process;

    current_cnt  <= std_logic_vector(cnt_reg);
    timeout_flag <= timeout_reg;
    wdt_irq      <= irq_reg;
    wdt_rst_out  <= '1' when rst_cnt > 0 else '0';
end Behavioral;