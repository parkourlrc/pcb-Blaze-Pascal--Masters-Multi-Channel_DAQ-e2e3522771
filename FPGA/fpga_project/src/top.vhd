library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;
use work.scope_pkg.all;

entity Oscilloscope_Top is
    Port (
        -- Main Clocks
        clk_100m        : in  std_logic;
        rst             : in  std_logic;
        
        -- ADC Inputs (100 MSPS)
        adc_ch1_data    : in  std_logic_vector(ADC_BITS-1 downto 0);
        adc_ch2_data    : in  std_logic_vector(ADC_BITS-1 downto 0);
        
        -- SPI Configuration (MCU -> FPGA)
        spi_cs          : in  std_logic;
        spi_sck         : in  std_logic;
        spi_mosi        : in  std_logic;
        
        -- Parallel Data Bus (FPGA -> MCU)
        mcu_rd_clk      : in  std_logic;
        mcu_ready       : out std_logic; -- Tells MCU "Data is ready"
        
        --8-bit Muxed Parallel Output
        mcu_data_out    : out std_logic_vector(7 downto 0) 
    );
end Oscilloscope_Top;

architecture Structural of Oscilloscope_Top is

    signal rst_active       : std_logic;
    -- Config Signals (From SPI)
    signal cfg_run          : std_logic;
    signal cfg_trig_level   : std_logic_vector(ADC_BITS-1 downto 0);
    signal cfg_trig_edge    : trig_edge_t;
    signal cfg_trig_pos     : buffer_ptr_t;
    signal cfg_trig_source  : std_logic; -- 0 = Ch1, 1 = Ch2 (Need to add this to SPI config!)
    signal cfg_decimation   : std_logic_vector(23 downto 0);

    -- DAQ Engine Signals
    signal trigger_data_mux : std_logic_vector(ADC_BITS-1 downto 0);
    signal daq_state        : acq_state_t;
    signal daq_wr_en        : std_logic;
    signal daq_wr_addr      : buffer_ptr_t;
    signal daq_stop_addr    : buffer_ptr_t;

    -- Parallel Read Signals
    signal read_addr        : buffer_ptr_t;
    signal ch_select        : std_logic;
    signal bram_ch1_out     : std_logic_vector(7 downto 0);
    signal bram_ch2_out     : std_logic_vector(7 downto 0);
    signal internal_ready   : std_logic;

begin

    rst_active <= not rst;

    -- =========================================================================
    -- 1. TRIGGER SOURCE MULTIPLEXER
    -- =========================================================================
    -- Route the selected channel to the trigger engine
    trigger_data_mux <= adc_ch1_data when cfg_trig_source = '0' else adc_ch2_data;

    -- Assign internal state to the physical pin
    -- Flag the MCU when DAQ goes into TRANSFER state
    internal_ready <= '1' when daq_state = TRANSFER else '0';
    mcu_ready      <= internal_ready;

    -- =========================================================================
    -- 2. DAQ TRIGGER ENGINE
    -- =========================================================================
    inst_DAQ: entity work.DAQ_Engine
    port map (
        clk             => clk_100m,
        rst             => rst_active,
        adc_data_A      => trigger_data_mux, -- Engine monitors this for edges
        
        cfg_trig_level  => cfg_trig_level,
        cfg_trig_edge   => cfg_trig_edge,
        cfg_trig_pos    => cfg_trig_pos,
        cfg_decimation  => cfg_decimation,
        cfg_run         => cfg_run,
        
        ram_wr_en       => daq_wr_en,
        ram_wr_addr     => daq_wr_addr,
        ram_wr_data     => open, -- Ignored, we route ADC data directly to BRAM
        
        out_state       => daq_state,
        out_stop_addr   => daq_stop_addr
    );

    -- =========================================================================
    -- 3. BRAM FOR CHANNEL 1
    -- =========================================================================
    inst_BRAM_CH1: entity work.Scope_BRAM
    port map (
        clk_A       => clk_100m,
        we_A        => daq_wr_en,
        addr_A      => daq_wr_addr,
        data_in_A   => adc_ch1_data,
        clk_B       => clk_100m,
        addr_B      => read_addr,
        data_out_B  => bram_ch1_out      -- Route to internal signal
    );

    -- =========================================================================
    -- 4. BRAM FOR CHANNEL 2
    -- =========================================================================
    inst_BRAM_CH2: entity work.Scope_BRAM
    port map (
        clk_A       => clk_100m,
        we_A        => daq_wr_en,
        addr_A      => daq_wr_addr,
        data_in_A   => adc_ch2_data,
        clk_B       => clk_100m,
        addr_B      => read_addr,
        data_out_B  => bram_ch2_out      -- Route to internal signal
    );

    -- =========================================================================
    -- 5. SPI CONFIGURATION SLAVE
    -- =========================================================================
    inst_SPI: entity work.SPI_Config
    port map (
        clk             => clk_100m,
        rst             => rst_active,
        spi_cs          => spi_cs,
        spi_sck         => spi_sck,
        spi_mosi        => spi_mosi,
        
        cfg_trig_source => cfg_trig_source,
        cfg_trig_level  => cfg_trig_level,
        cfg_trig_edge   => cfg_trig_edge,
        cfg_trig_pos    => cfg_trig_pos,
        cfg_decimation  => cfg_decimation,
        cfg_run         => cfg_run
    );

    -- =========================================================================
    -- 6. MCU PARALLEL READ INTERFACE
    -- =========================================================================
    inst_Read_IF: entity work.Parallel_Read_Iface
    port map (
        clk             => clk_100m,
        rst             => rst_active,
        enable_read     => internal_ready,
        stop_addr       => daq_stop_addr,
        mcu_rd_clk      => mcu_rd_clk,
        bram_addr_B     => read_addr,
        ch_select       => ch_select     -- Grab the new flag!
    );

    -- THE 8-BIT OUTPUT MULTIPLEXER
    -- Instantly switches from Ch1 to Ch2 after 512 reads!
    mcu_data_out <= bram_ch1_out when ch_select = '0' else bram_ch2_out;

end Structural;