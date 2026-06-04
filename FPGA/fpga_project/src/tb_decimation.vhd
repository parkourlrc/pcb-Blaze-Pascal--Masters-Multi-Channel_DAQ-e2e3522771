library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;
use work.scope_pkg.all;

entity tb_Oscilloscope_Dec is
-- Testbench has no ports!
end tb_Oscilloscope_Dec;

architecture sim of tb_Oscilloscope_Dec is

    -- Signals to connect to the Top module
    signal clk_100m     : std_logic := '0';
    signal rst          : std_logic := '1';
    
    signal adc_ch1_data : std_logic_vector(7 downto 0) := (others => '0');
    signal adc_ch2_data : std_logic_vector(7 downto 0) := (others => '0');
    
    signal spi_cs       : std_logic := '1';
    signal spi_sck      : std_logic := '0';
    signal spi_mosi     : std_logic := '0';
    
    signal mcu_rd_clk   : std_logic := '0';
    signal mcu_ready    : std_logic;
    signal mcu_data_out : std_logic_vector(7 downto 0);

    -- Clock period definition
    constant CLK_PERIOD : time := 10 ns; -- 100 MHz
    
    -- Helper procedure to send SPI commands easily in the testbench
    procedure send_spi(
        addr  : in std_logic_vector(7 downto 0);
        data  : in std_logic_vector(7 downto 0);
        signal cs   : out std_logic;
        signal sck  : out std_logic;
        signal mosi : out std_logic
    ) is
        variable payload : std_logic_vector(15 downto 0) := addr & data;
    begin
        cs <= '0';
        wait for 50 ns;
        for i in 15 downto 0 loop
            mosi <= payload(i);
            wait for 20 ns;
            sck <= '1';
            wait for 20 ns;
            sck <= '0';
            wait for 20 ns;
        end loop;
        cs <= '1';
        wait for 50 ns;
    end procedure;

begin

    -- Instantiate the Unit Under Test (UUT)
    UUT: entity work.Oscilloscope_Top
    port map (
        clk_100m     => clk_100m,
        rst          => rst,
        adc_ch1_data => adc_ch1_data,
        adc_ch2_data => adc_ch2_data,
        spi_cs       => spi_cs,
        spi_sck      => spi_sck,
        spi_mosi     => spi_mosi,
        mcu_rd_clk   => mcu_rd_clk,
        mcu_ready    => mcu_ready,
        mcu_data_out => mcu_data_out
    );

    -- 1. Generate 100MHz System Clock
    clk_100m <= not clk_100m after CLK_PERIOD / 2;

    -- 2. Generate Dummy ADC Data (Triangle Waves)
    process(clk_100m)
        variable ch1_cnt : unsigned(7 downto 0) := x"00";
        variable ch2_cnt : unsigned(7 downto 0) := x"FF";
    begin
        if rising_edge(clk_100m) then
            ch1_cnt := ch1_cnt - 1; -- Ramps up
            ch2_cnt := ch2_cnt + 2; -- Ramps down
            adc_ch1_data <= std_logic_vector(ch1_cnt);
            adc_ch2_data <= std_logic_vector(ch2_cnt);
        end if;
    end process;

    -- 3. The Main Test Sequence (Simulating the MCU)
    process
    begin
        -- Hold Reset
        rst <= '1';
        wait for 100 ns;
        rst <= '0';
        wait for 100 ns;

        -- =========================================================
        -- TEST 1: NO DECIMATION (100 MSPS)
        -- =========================================================
        report "--- TEST 1: NO DECIMATION ---";
        send_spi(x"01", x"80", spi_cs, spi_sck, spi_mosi); -- Level = 128
        send_spi(x"02", x"80", spi_cs, spi_sck, spi_mosi); -- Prefill = 256
        
        -- Set Decimation to 0
        send_spi(x"03", x"00", spi_cs, spi_sck, spi_mosi); -- Low Byte = 0
        send_spi(x"04", x"00", spi_cs, spi_sck, spi_mosi); -- Mid Byte = 0
        send_spi(x"05", x"00", spi_cs, spi_sck, spi_mosi); -- High Byte= 0
        
        report "Starting Capture 1...";
        send_spi(x"00", x"01", spi_cs, spi_sck, spi_mosi); -- Run=1

        wait until mcu_ready = '1';
        report "Triggered! Reading RAM 1...";

        for i in 0 to 1023 loop
            wait for 20 ns; mcu_rd_clk <= '1'; wait for 20 ns; mcu_rd_clk <= '0';
        end loop;

        -- =========================================================
        -- TEST 2: DECIMATION = 3 (Effective 25 MSPS)
        -- =========================================================
        report "--- TEST 2: DECIMATION = 3 ---";
        
        -- 1. Stop the Engine 
        send_spi(x"00", x"00", spi_cs, spi_sck, spi_mosi); 
        wait for 200 ns; 
        
        -- 2. Set Decimation to 3 (Keep 1 sample out of every 4)
        send_spi(x"03", x"03", spi_cs, spi_sck, spi_mosi);
        
        -- 3. Start Capture 
        report "Starting Capture 2...";
        send_spi(x"00", x"01", spi_cs, spi_sck, spi_mosi);

        wait until mcu_ready = '1';
        report "Triggered! Reading RAM 2...";

        for i in 0 to 1023 loop
            wait for 20 ns; mcu_rd_clk <= '1'; wait for 20 ns; mcu_rd_clk <= '0';
        end loop;

        report "Simulation Finished Successfully!";
        wait;
    end process;

end sim;