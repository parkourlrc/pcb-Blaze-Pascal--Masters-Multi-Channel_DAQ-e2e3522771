--The gathering of all constants across the whole project to keep the language between blocks consistent and easy to manage

library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

package scope_pkg is

    constant ADC_BITS : integer := 8;
    type trig_edge_t is (RISING_EDGE_T, FALLING_EDGE_T);
    type trig_mode_t is (SINGLE, NORMAL, AUTO);
    type acq_state_t is (STOP, PRE_FILL, ARMED, POST_FILL, TRANSFER);
        -- STOP: Wait for "Run" signal.
        -- PRE_FILL: Write to buffer until it is half full. Ignore triggers.
        -- ARMED: Continue writing (shifting). Listen for trigger_event OR auto_timer_expired.
        -- POST_FILL: Continue writing until the second half of the buffer is full.
        -- TRANSFER/DISPLAY: Freeze the buffer. Signal the CPU/Display that data is ready.
        -- EVALUATE: 
            -- If Mode = Single → Go to STOP.
            -- If Mode = Normal/Auto → Go to PRE_FILL. 

end package;

