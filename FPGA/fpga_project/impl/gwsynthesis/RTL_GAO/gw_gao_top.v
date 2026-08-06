module gw_gao(
    clk_100m,
    \adc_ch1_data[7] ,
    \adc_ch1_data[6] ,
    \adc_ch1_data[5] ,
    \adc_ch1_data[4] ,
    \adc_ch1_data[3] ,
    \adc_ch1_data[2] ,
    \adc_ch1_data[1] ,
    \adc_ch1_data[0] ,
    \adc_ch2_data[7] ,
    \adc_ch2_data[6] ,
    \adc_ch2_data[5] ,
    \adc_ch2_data[4] ,
    \adc_ch2_data[3] ,
    \adc_ch2_data[2] ,
    \adc_ch2_data[1] ,
    \adc_ch2_data[0] ,
    \daq_state[2] ,
    \daq_state[1] ,
    \daq_state[0] ,
    \inst_DAQ/ram_wr_addr[8] ,
    \inst_DAQ/ram_wr_addr[7] ,
    \inst_DAQ/ram_wr_addr[6] ,
    \inst_DAQ/ram_wr_addr[5] ,
    \inst_DAQ/ram_wr_addr[4] ,
    \inst_DAQ/ram_wr_addr[3] ,
    \inst_DAQ/ram_wr_addr[2] ,
    \inst_DAQ/ram_wr_addr[1] ,
    \inst_DAQ/ram_wr_addr[0] ,
    mcu_ready,
    mcu_rd_clk,
    \read_addr[8] ,
    \read_addr[7] ,
    \read_addr[6] ,
    \read_addr[5] ,
    \read_addr[4] ,
    \read_addr[3] ,
    \read_addr[2] ,
    \read_addr[1] ,
    \read_addr[0] ,
    \mcu_data_out[7] ,
    \mcu_data_out[6] ,
    \mcu_data_out[5] ,
    \mcu_data_out[4] ,
    \mcu_data_out[3] ,
    \mcu_data_out[2] ,
    \mcu_data_out[1] ,
    \mcu_data_out[0] ,
    \cfg_trig_level[7] ,
    \cfg_trig_level[6] ,
    \cfg_trig_level[5] ,
    \cfg_trig_level[4] ,
    \cfg_trig_level[3] ,
    \cfg_trig_level[2] ,
    \cfg_trig_level[1] ,
    \cfg_trig_level[0] ,
    cfg_run,
    spi_cs,
    tms_pad_i,
    tck_pad_i,
    tdi_pad_i,
    tdo_pad_o
);

input clk_100m;
input \adc_ch1_data[7] ;
input \adc_ch1_data[6] ;
input \adc_ch1_data[5] ;
input \adc_ch1_data[4] ;
input \adc_ch1_data[3] ;
input \adc_ch1_data[2] ;
input \adc_ch1_data[1] ;
input \adc_ch1_data[0] ;
input \adc_ch2_data[7] ;
input \adc_ch2_data[6] ;
input \adc_ch2_data[5] ;
input \adc_ch2_data[4] ;
input \adc_ch2_data[3] ;
input \adc_ch2_data[2] ;
input \adc_ch2_data[1] ;
input \adc_ch2_data[0] ;
input \daq_state[2] ;
input \daq_state[1] ;
input \daq_state[0] ;
input \inst_DAQ/ram_wr_addr[8] ;
input \inst_DAQ/ram_wr_addr[7] ;
input \inst_DAQ/ram_wr_addr[6] ;
input \inst_DAQ/ram_wr_addr[5] ;
input \inst_DAQ/ram_wr_addr[4] ;
input \inst_DAQ/ram_wr_addr[3] ;
input \inst_DAQ/ram_wr_addr[2] ;
input \inst_DAQ/ram_wr_addr[1] ;
input \inst_DAQ/ram_wr_addr[0] ;
input mcu_ready;
input mcu_rd_clk;
input \read_addr[8] ;
input \read_addr[7] ;
input \read_addr[6] ;
input \read_addr[5] ;
input \read_addr[4] ;
input \read_addr[3] ;
input \read_addr[2] ;
input \read_addr[1] ;
input \read_addr[0] ;
input \mcu_data_out[7] ;
input \mcu_data_out[6] ;
input \mcu_data_out[5] ;
input \mcu_data_out[4] ;
input \mcu_data_out[3] ;
input \mcu_data_out[2] ;
input \mcu_data_out[1] ;
input \mcu_data_out[0] ;
input \cfg_trig_level[7] ;
input \cfg_trig_level[6] ;
input \cfg_trig_level[5] ;
input \cfg_trig_level[4] ;
input \cfg_trig_level[3] ;
input \cfg_trig_level[2] ;
input \cfg_trig_level[1] ;
input \cfg_trig_level[0] ;
input cfg_run;
input spi_cs;
input tms_pad_i;
input tck_pad_i;
input tdi_pad_i;
output tdo_pad_o;

wire clk_100m;
wire \adc_ch1_data[7] ;
wire \adc_ch1_data[6] ;
wire \adc_ch1_data[5] ;
wire \adc_ch1_data[4] ;
wire \adc_ch1_data[3] ;
wire \adc_ch1_data[2] ;
wire \adc_ch1_data[1] ;
wire \adc_ch1_data[0] ;
wire \adc_ch2_data[7] ;
wire \adc_ch2_data[6] ;
wire \adc_ch2_data[5] ;
wire \adc_ch2_data[4] ;
wire \adc_ch2_data[3] ;
wire \adc_ch2_data[2] ;
wire \adc_ch2_data[1] ;
wire \adc_ch2_data[0] ;
wire \daq_state[2] ;
wire \daq_state[1] ;
wire \daq_state[0] ;
wire \inst_DAQ/ram_wr_addr[8] ;
wire \inst_DAQ/ram_wr_addr[7] ;
wire \inst_DAQ/ram_wr_addr[6] ;
wire \inst_DAQ/ram_wr_addr[5] ;
wire \inst_DAQ/ram_wr_addr[4] ;
wire \inst_DAQ/ram_wr_addr[3] ;
wire \inst_DAQ/ram_wr_addr[2] ;
wire \inst_DAQ/ram_wr_addr[1] ;
wire \inst_DAQ/ram_wr_addr[0] ;
wire mcu_ready;
wire mcu_rd_clk;
wire \read_addr[8] ;
wire \read_addr[7] ;
wire \read_addr[6] ;
wire \read_addr[5] ;
wire \read_addr[4] ;
wire \read_addr[3] ;
wire \read_addr[2] ;
wire \read_addr[1] ;
wire \read_addr[0] ;
wire \mcu_data_out[7] ;
wire \mcu_data_out[6] ;
wire \mcu_data_out[5] ;
wire \mcu_data_out[4] ;
wire \mcu_data_out[3] ;
wire \mcu_data_out[2] ;
wire \mcu_data_out[1] ;
wire \mcu_data_out[0] ;
wire \cfg_trig_level[7] ;
wire \cfg_trig_level[6] ;
wire \cfg_trig_level[5] ;
wire \cfg_trig_level[4] ;
wire \cfg_trig_level[3] ;
wire \cfg_trig_level[2] ;
wire \cfg_trig_level[1] ;
wire \cfg_trig_level[0] ;
wire cfg_run;
wire spi_cs;
wire tms_pad_i;
wire tck_pad_i;
wire tdi_pad_i;
wire tdo_pad_o;
wire tms_i_c;
wire tck_i_c;
wire tdi_i_c;
wire tdo_o_c;
wire [9:0] control0;
wire gao_jtag_tck;
wire gao_jtag_reset;
wire run_test_idle_er1;
wire run_test_idle_er2;
wire shift_dr_capture_dr;
wire update_dr;
wire pause_dr;
wire enable_er1;
wire enable_er2;
wire gao_jtag_tdi;
wire tdo_er1;

IBUF tms_ibuf (
    .I(tms_pad_i),
    .O(tms_i_c)
);

IBUF tck_ibuf (
    .I(tck_pad_i),
    .O(tck_i_c)
);

IBUF tdi_ibuf (
    .I(tdi_pad_i),
    .O(tdi_i_c)
);

OBUF tdo_obuf (
    .I(tdo_o_c),
    .O(tdo_pad_o)
);

GW_JTAG  u_gw_jtag(
    .tms_pad_i(tms_i_c),
    .tck_pad_i(tck_i_c),
    .tdi_pad_i(tdi_i_c),
    .tdo_pad_o(tdo_o_c),
    .tck_o(gao_jtag_tck),
    .test_logic_reset_o(gao_jtag_reset),
    .run_test_idle_er1_o(run_test_idle_er1),
    .run_test_idle_er2_o(run_test_idle_er2),
    .shift_dr_capture_dr_o(shift_dr_capture_dr),
    .update_dr_o(update_dr),
    .pause_dr_o(pause_dr),
    .enable_er1_o(enable_er1),
    .enable_er2_o(enable_er2),
    .tdi_o(gao_jtag_tdi),
    .tdo_er1_i(tdo_er1),
    .tdo_er2_i(1'b0)
);

gw_con_top  u_icon_top(
    .tck_i(gao_jtag_tck),
    .tdi_i(gao_jtag_tdi),
    .tdo_o(tdo_er1),
    .rst_i(gao_jtag_reset),
    .control0(control0[9:0]),
    .enable_i(enable_er1),
    .shift_dr_capture_dr_i(shift_dr_capture_dr),
    .update_dr_i(update_dr)
);

ao_top_0  u_la0_top(
    .control(control0[9:0]),
    .trig0_i(mcu_ready),
    .data_i({clk_100m,\adc_ch1_data[7] ,\adc_ch1_data[6] ,\adc_ch1_data[5] ,\adc_ch1_data[4] ,\adc_ch1_data[3] ,\adc_ch1_data[2] ,\adc_ch1_data[1] ,\adc_ch1_data[0] ,\adc_ch2_data[7] ,\adc_ch2_data[6] ,\adc_ch2_data[5] ,\adc_ch2_data[4] ,\adc_ch2_data[3] ,\adc_ch2_data[2] ,\adc_ch2_data[1] ,\adc_ch2_data[0] ,\daq_state[2] ,\daq_state[1] ,\daq_state[0] ,\inst_DAQ/ram_wr_addr[8] ,\inst_DAQ/ram_wr_addr[7] ,\inst_DAQ/ram_wr_addr[6] ,\inst_DAQ/ram_wr_addr[5] ,\inst_DAQ/ram_wr_addr[4] ,\inst_DAQ/ram_wr_addr[3] ,\inst_DAQ/ram_wr_addr[2] ,\inst_DAQ/ram_wr_addr[1] ,\inst_DAQ/ram_wr_addr[0] ,mcu_ready,mcu_rd_clk,\read_addr[8] ,\read_addr[7] ,\read_addr[6] ,\read_addr[5] ,\read_addr[4] ,\read_addr[3] ,\read_addr[2] ,\read_addr[1] ,\read_addr[0] ,\mcu_data_out[7] ,\mcu_data_out[6] ,\mcu_data_out[5] ,\mcu_data_out[4] ,\mcu_data_out[3] ,\mcu_data_out[2] ,\mcu_data_out[1] ,\mcu_data_out[0] ,\cfg_trig_level[7] ,\cfg_trig_level[6] ,\cfg_trig_level[5] ,\cfg_trig_level[4] ,\cfg_trig_level[3] ,\cfg_trig_level[2] ,\cfg_trig_level[1] ,\cfg_trig_level[0] ,cfg_run,spi_cs}),
    .clk_i(clk_100m)
);

endmodule
