library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;
use work.scope_pkg.all;

entity Parallel_Read_Iface is
    Port (
        clk             : in  std_logic;
        rst             : in  std_logic;
        
        enable_read     : in  std_logic; -- Connected to DAQ state internally
        stop_addr       : in  buffer_ptr_t;
        mcu_rd_clk      : in  std_logic;
        
        bram_addr_B     : out buffer_ptr_t; -- Address to read from BRAM (Driven by MCU read clock)
        ch_select       : out std_logic
    );
end Parallel_Read_Iface;

architecture rtl of Parallel_Read_Iface is
    signal rd_sync_1, rd_sync_2  : std_logic := '0';
    signal read_cnt : integer range 0 to (BUFFER_SIZE * 2) - 1 := 0; -- Counts from 0 to 1023 for 512 samples/channel
    signal ch_select_reg : std_logic := '0';

begin
    process(clk)
    begin
        if rising_edge(clk) then
            if rst = '1' then
                read_cnt <= 0;
                ch_select_reg <= '0';
            else
                rd_sync_1 <= mcu_rd_clk; 
                rd_sync_2 <= rd_sync_1;
                
                -- Auto-Reset: If not in TRANSFER mode, stay locked at 0
                if enable_read = '0' then
                    read_cnt <= 0;
                    
                -- Increment on RISING EDGE of MCU read clock
                elsif rd_sync_1 = '1' and rd_sync_2 = '0' then
                    if read_cnt = (BUFFER_SIZE * 2) - 1 then
                        read_cnt <= 0;
                    else
                        read_cnt <= read_cnt + 1;
                    end if;
                end if;

                -- PIPELINE ALIGNMENT: Update the Mux 1 cycle after read_cnt updates.
                -- This perfectly matches the 1-cycle BRAM read latency!
                if read_cnt < BUFFER_SIZE then
                    ch_select_reg <= '0';
                else
                    ch_select_reg <= '1';
                end if;

            end if;
        end if;
    end process;

    -- The magic math (Synthesis tool will optimize this to just wire routing)
    -- -2 is needed to compenaste for the latency of DAQ engine
    bram_addr_B <= (stop_addr - 2 + (read_cnt mod BUFFER_SIZE)) mod BUFFER_SIZE;
    --bram_addr_B <= read_cnt mod BUFFER_SIZE;

    -- Channel select goes high automatically when we pass 512
    ch_select <= ch_select_reg;

end rtl;