library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;
use work.scope_pkg.all;

entity SPI_Config is
    Port (
        clk             : in  std_logic; -- 100 MHz System Clock
        rst             : in  std_logic;
        
        -- SPI Pins from MCU
        spi_cs          : in  std_logic; -- Active Low
        spi_sck         : in  std_logic;
        spi_mosi        : in  std_logic;
        
        -- Outputs to DAQ Engine
        cfg_trig_source : out std_logic; -- 0 = Ch1, 1 = Ch2
        cfg_trig_level  : out std_logic_vector(ADC_BITS-1 downto 0);
        cfg_trig_edge   : out trig_edge_t;
        cfg_trig_pos    : out buffer_ptr_t;
        cfg_decimation  : out std_logic_vector(23 downto 0); 
        cfg_run         : out std_logic
    );
end SPI_Config;

architecture rtl of SPI_Config is

    -- Shift register for incoming data
    signal shift_reg : std_logic_vector(15 downto 0) := (others => '0');
    
    -- Synchronizers for asynchronous MCU inputs
    signal sck_sync_1, sck_sync_2   : std_logic := '0';
    signal cs_sync_1,  cs_sync_2    : std_logic := '1';
    signal mosi_sync_1, mosi_sync_2 : std_logic := '0';
    
    -- Internal Configuration Registers (Defaults)
    signal reg_run        : std_logic := '0';
    signal reg_trig_level : std_logic_vector(7 downto 0) := x"80"; -- Midpoint default
    signal reg_trig_edge  : trig_edge_t := RISING_EDGE_T;
    signal reg_trig_pos   : buffer_ptr_t := BUFFER_SIZE / 2;       -- Center trigger default\
    signal reg_trig_source : std_logic := '0';
    signal reg_decimation : std_logic_vector(23 downto 0) := (others => '0');

begin

    process(clk)
    begin
        if rising_edge(clk) then
            if rst = '1' then
                reg_run <= '0';
                -- Default resets omitted for brevity, but run goes to 0 safely.
            else
                -- 1. Synchronize SPI inputs to 100MHz clock to prevent metastability
                sck_sync_1  <= spi_sck;   sck_sync_2  <= sck_sync_1;
                cs_sync_1   <= spi_cs;    cs_sync_2   <= cs_sync_1;
                mosi_sync_1 <= spi_mosi;  mosi_sync_2 <= mosi_sync_1;
                
                -- 2. Shift data in on the rising edge of SCK
                -- (Edge detection: current state is 1, previous state is 0)
                if sck_sync_1 = '1' and sck_sync_2 = '0' then
                    if cs_sync_2 = '0' then
                        shift_reg <= shift_reg(14 downto 0) & mosi_sync_2;
                    end if;
                end if;
                
                -- 3. Latch data to registers when CS goes HIGH (End of transaction)
                if cs_sync_1 = '1' and cs_sync_2 = '0' then
                    case shift_reg(15 downto 8) is -- Address is top 8 bits
                        
                        when x"00" => -- Control Register
                            reg_run <= shift_reg(0);
                            if shift_reg(1) = '0' then
                                reg_trig_edge <= RISING_EDGE_T;
                            else
                                reg_trig_edge <= FALLING_EDGE_T;
                            end if;

                            reg_trig_source <= shift_reg(2); 
                            
                        when x"01" => -- Trigger Level Register
                            reg_trig_level <= shift_reg(7 downto 0);
                            
                        when x"02" => -- Trigger Position (Mapped to 0-BUFFER_SIZE)
                            -- Assuming MCU sends a simplified 0-255 value, we scale it
                            -- For now, just take it directly if buffer is 512 (needs mapping later)
                            reg_trig_pos <= to_integer(unsigned(shift_reg(7 downto 0))) * 2;
                            
                        when x"03" => -- Decimation Low Byte
                            reg_decimation(7 downto 0) <= shift_reg(7 downto 0);
                            
                        when x"04" => -- Decimation Mid Byte
                            reg_decimation(15 downto 8) <= shift_reg(7 downto 0);
                            
                        when x"05" => -- Decimation High Byte
                            reg_decimation(23 downto 16) <= shift_reg(7 downto 0);

                        when others =>
                            null;
                    end case;
                end if;
            end if;
        end if;
    end process;

    -- Wire internal registers to outputs
    cfg_run        <= reg_run;
    cfg_trig_level <= reg_trig_level;
    cfg_trig_edge  <= reg_trig_edge;
    cfg_trig_pos   <= reg_trig_pos;
    cfg_trig_source <= reg_trig_source;
    cfg_decimation <= reg_decimation;

end rtl;