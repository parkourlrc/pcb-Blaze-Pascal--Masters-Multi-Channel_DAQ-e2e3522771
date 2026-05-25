library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

package scope_pkg is

    -- System Constants
    constant ADC_BITS    : integer := 8;
    constant BUFFER_SIZE : integer := 512;
    
    -- Sub-type for pointers (keeps math clean without needing large integers)
    subtype buffer_ptr_t is integer range 0 to BUFFER_SIZE - 1;

    -- Enums
    type trig_edge_t is (RISING_EDGE_T, FALLING_EDGE_T);
    type trig_mode_t is (SINGLE, NORMAL, AUTO);
    type acq_state_t is (STOP, PREFILL, ARMED, TRIGGED, TRANSFER);

    -- Memory Array Type
    type ram_type is array (0 to BUFFER_SIZE-1) of std_logic_vector(ADC_BITS-1 downto 0);

end package;
