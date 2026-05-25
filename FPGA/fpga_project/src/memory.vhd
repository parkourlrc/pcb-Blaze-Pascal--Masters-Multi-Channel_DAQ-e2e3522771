library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;
use work.scope_pkg.all;


entity Scope_BRAM is
    Port (
        -- PORT A: FPGA Write Domain (100 MHz)
        clk_A       : in  std_logic;    -- Clock for Port A
        we_A        : in  std_logic;    -- Write Enable for Port A
        addr_A      : in  buffer_ptr_t; -- Write Address for Port A
        data_in_A   : in  std_logic_vector(ADC_BITS-1 downto 0); -- Data Input for Port A
        
        -- PORT B: MCU Read Domain (Asynchronous/Slow)
        clk_B       : in  std_logic; -- Driven by MCU parallel clock pin
        addr_B      : in  buffer_ptr_t; -- Read Address for Port B
        data_out_B  : out std_logic_vector(ADC_BITS-1 downto 0)
    );
end Scope_BRAM;

architecture rtl of Scope_BRAM is
    -- Our memory array from the package
    signal ram : ram_type := (others => (others => '0'));
    
    -- Register for the read output (required for BRAM inference)
    signal read_data_reg : std_logic_vector(ADC_BITS-1 downto 0);
begin

    -- PORT A: Synchronous Write
    process(clk_A)
    begin
        if rising_edge(clk_A) then
            if we_A = '1' then
                ram(addr_A) <= data_in_A;
            end if;
        end if;
    end process;

    -- PORT B: Synchronous Read
    -- Important: BRAM requires the read address to be clocked!
    process(clk_B)
    begin
        if rising_edge(clk_B) then
            read_data_reg <= ram(addr_B);
        end if;
    end process;
    
    data_out_B <= read_data_reg;

end rtl;