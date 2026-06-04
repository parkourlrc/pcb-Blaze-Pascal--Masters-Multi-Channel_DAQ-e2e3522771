echo Starting GHDL Build Sequence...
ghdl -a --std=08 fpga_project\src\scope_pkg.vhd
ghdl -a --std=08 fpga_project\src\scope_capture.vhd
ghdl -a --std=08 fpga_project\src\memory.vhd
ghdl -a --std=08 fpga_project\src\spi_slave.vhd
ghdl -a --std=08 fpga_project\src\mcu_read_iface.vhd
ghdl -a --std=08 fpga_project\src\top.vhd 
ghdl -a --std=08 fpga_project\src\tb_decimation.vhd
ghdl -e --std=08 tb_Oscilloscope_Dec
ghdl -r --std=08 tb_Oscilloscope_Dec --vcd=wave.vcd --stop-time=200us
gtkwave wave.vcd