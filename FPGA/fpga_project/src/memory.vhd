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
    
    component Gowin_SDPB
        port (        
        
        clka:   in std_logic;
        cea:    in std_logic;
        reseta: in std_logic;
        clkb:   in std_logic;
        ceb:    in std_logic;
        resetb: in std_logic;
        oce:    in std_logic;
        ada:    in std_logic_vector(8 downto 0);
        din:    in std_logic_vector(7 downto 0);
        adb:    in std_logic_vector(8 downto 0);
        dout:   out std_logic_vector(7 downto 0)
        );
    end component;
begin

    u_bram: Gowin_SDPB
        port map (
            clka    => clk_A,
            cea     => we_A,
            reseta  => '0',
            clkb    => clk_B,
            ceb     => '1',
            resetb  => '0',
            oce     => '1',
            ada     => std_logic_vector(to_unsigned(addr_A, 9)),
            din     => data_in_A,
            adb     => std_logic_vector(to_unsigned(addr_B, 9)),
            dout    => data_out_B
        );

end rtl;