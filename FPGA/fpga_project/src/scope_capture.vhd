library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;
use work.scope_pkg.all;

-------------------------------------------------------------------------------------

entity DAQ_Engine is
    Port (
        -- Inputs
        clk             : in std_logic;                                 -- ADC clock 
        rst             : in std_logic;                                 -- Active High Reset
        adc_data_A      : in std_logic_vector(ADC_BITS-1 downto 0);
        
        -- Configuration from MCU
        cfg_trig_level  : in  std_logic_vector(ADC_BITS-1 downto 0);
        cfg_trig_edge   : in  trig_edge_t;
        cfg_trig_pos    : in  buffer_ptr_t; -- e.g. 256 for center screen trigger
        cfg_decimation  : in  std_logic_vector(23 downto 0); 
        cfg_run         : in  std_logic;    -- MCU tells FPGA to start

        -- RAM Interface (Connects to Dual-Port BRAM later)
        ram_wr_en       : out std_logic;
        ram_wr_addr     : out buffer_ptr_t;
        ram_wr_data     : out std_logic_vector(ADC_BITS-1 downto 0);
        
        -- Outputs to MCU Interface
        out_state       : out acq_state_t;
        out_stop_addr   : out buffer_ptr_t  -- Where in RAM the trigger happened
    );
end DAQ_Engine;

-------------------------------------------------------------------------------------

architecture Behavioral of DAQ_Engine is

    -- Internal Registers
    signal state        : acq_state_t := STOP;
    signal current_data : unsigned(ADC_BITS-1 downto 0) := (others => '0');
    signal prev_data    : unsigned(ADC_BITS-1 downto 0) := (others => '0');
    signal trig_level_u : unsigned(ADC_BITS-1 downto 0) := (others => '0');
    signal reg_stop_addr: buffer_ptr_t := 0;

    -- Pointers and Counters
    signal wr_ptr       : buffer_ptr_t := 0;
    signal prefill_cnt  : integer range 0 to BUFFER_SIZE := 0;
    signal postfill_cnt : integer range 0 to BUFFER_SIZE := 0;
    signal decim_cnt    : unsigned(23 downto 0) := (others => '0');
    signal sample_en    : std_logic := '0';

    signal trigger_match: std_logic := '0';

begin

    process(clk)
    begin
        if rising_edge(clk) then
            if rst = '1' then
                state           <= STOP;

                ram_wr_en       <= '0';
                ram_wr_addr     <= 0;
                ram_wr_data     <= (others => '0');

                wr_ptr          <= 0;
                prefill_cnt     <= 0;
                postfill_cnt    <= 0;

            else
                trig_level_u    <= unsigned(cfg_trig_level);
                current_data    <= unsigned(adc_data_A);
                --prev_data       <= current_data;

                -- DECIMATION COUNTER LOGIC
                if cfg_run = '0' then
                    decim_cnt <= (others => '0'); -- Reset when idle
                    sample_en <= '0';
                    -- 2. Global Override: If MCU aborts
                    -- If MCU aborts run at any point, force back to STOP
                    state <= STOP;

                elsif decim_cnt >= unsigned(cfg_decimation) then
                    decim_cnt <= (others => '0');
                    sample_en <= '1'; -- Fire the pulse!
                else
                    decim_cnt <= decim_cnt + 1;
                    sample_en <= '0'; -- Wait
                end if;

                -- ONLY process data when sample_en is high!
                if sample_en = '1' then
                    prev_data       <= current_data;
                    -- 1. Default Assignments (Will be overridden by specific states)
                    ram_wr_en       <= '1';     -- Enable writing to RAM by default, STOP turns it off  
                    ram_wr_data     <= adc_data_A; -- Write fresh data
                    ram_wr_addr     <= wr_ptr;     -- Write to current pointer 

                    -- Default pointer increment
                    -- Buffer indexing for every sample, STOP doesn't index
                    if wr_ptr = BUFFER_SIZE - 1 then 
                        wr_ptr <= 0; 
                    else 
                        wr_ptr <= wr_ptr + 1; 
                    end if; 

                    -- PIPELINE THE TRIGGER MATH HERE:
                    if (cfg_trig_edge = RISING_EDGE_T  and (prev_data < trig_level_u) and (current_data >= trig_level_u)) or
                       (cfg_trig_edge = FALLING_EDGE_T and (prev_data > trig_level_u) and (current_data <= trig_level_u)) then
                        trigger_match <= '1';
                    else
                        trigger_match <= '0';
                    end if;
                else
                    -- If not sampling, freeze the RAM write
                    ram_wr_en <= '0';
                    wr_ptr    <= wr_ptr;
                end if;

                if sample_en = '1' or state = STOP or state = TRANSFER then
                    case state is
                        when STOP =>
                            ram_wr_en <= '0';
                            wr_ptr    <= wr_ptr; -- OVERRIDE: Freeze the pointer!
                            if cfg_run = '1' then
                                state       <= PREFILL;
                                prefill_cnt <= 0;
                                wr_ptr      <= 0;
                            end if;

                        when PREFILL =>
                            -- Wait until we have enough pre-trigger data
                            if prefill_cnt >= cfg_trig_pos then
                                state <= ARMED;
                            else
                                prefill_cnt <= prefill_cnt + 1;
                            end if;

                        when ARMED =>

                            -- Trigger detection
                            -- State Machine now only checks a single Flip-Flop!
                            if trigger_match = '1' then
                                state         <= TRIGGED;
                                postfill_cnt  <= 0;
                            end if;
                            
                        when TRIGGED =>
                            -- Stop capturing when post-trigger fills the rest of the buffer
                            if postfill_cnt >= (BUFFER_SIZE - cfg_trig_pos - 1) then
                                state <= TRANSFER;
                                reg_stop_addr <= wr_ptr;  
                            else
                                postfill_cnt <= postfill_cnt + 1; 
                            end if;
                        
                        when TRANSFER =>
                            ram_wr_en <= '0';    -- OVERRIDE: Stop writing to memory!
                            wr_ptr    <= wr_ptr; -- OVERRIDE: Freeze the pointer so stop_addr doesn't move!
                            -- Wait here indefinitely until MCU pulls cfg_run to '0'.
                            -- (The global override at the top of the process handles the transition back to STOP).

                        when others =>
                            state <= STOP;
                    end case;
                end if;
            end if;
        end if;
    end process;
    out_state <= state;
    out_stop_addr <= reg_stop_addr;
end Behavioral;