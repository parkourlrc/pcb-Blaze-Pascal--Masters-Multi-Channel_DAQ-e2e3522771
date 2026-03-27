
-- Trigger logic block:
    --  This block takes in the signal bus from the FPGA input and uses trigger logic to send the signal to
    --be written to RAM. The most basic condition is that the signal passes through a reference point going 
    --up or down. Afer such behavior is detected the trigger block will send the signal to RAM until RAM frame
    --is filled up. Then the trigger can look for next trigger event.
    --  The input to this block is the bus straight from the ADC (might be delayed to match signal propagation times).
    --The signal is then converted from a bus to an unsigned value and compared with a value passed from further up.
    --If the signal passes through the value the trigger condition is detected and the logic is latched to pass the
    --signal further until it is unlatched by, for example, RAM frame full flag. Then the logic reasumes its search.
    --The block is clocked by an external signal or internal clock depending on pcb config.


library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

library work;
use work.scope_pkg.all;

entity trigger is
    Port ( 
        clk : in std_logic;                                             --Clock             
        en: in std_logic;                                               --Trigger block enable
        trig_dir: in trig_edge_t;                                       --Trigger direction: rising/falling edge
        comp: in unsigned(ADC_BITS-1 downto 0);                         --Comparison value
        input_channel : in std_logic_vector(ADC_BITS-1 downto 0);       --8 bit paralel input signal
        trigged : out std_logic;
        output : out unsigned(ADC_BITS-1 downto 0)                      --Unsigned value output passthrough
    );
end trigger;


architecture Behavioral of trigger is

    signal sample: unsigned(ADC_BITS-1 downto 0) := (others => '0');
    signal sample_mem: unsigned(ADC_BITS-1 downto 0) := (others => '0');

begin

    process(clk)
    begin
        if rising_edge(clk) then
            sample <= unsigned(input_channel);
            output <= unsigned(input_channel);
            sample_mem <= sample;
            
            if trig_dir = RISING_EDGE_T and sample_mem < comp and sample >= comp then
                trigged <= '1';
            elsif trig_dir = FALLING_EDGE_T and sample_mem > comp and sample <= comp then
                trigged <= '1';
            else
                trigged <= '0';
            end if;
        else
            null;
        end if;
    end process;

end Behavioral;