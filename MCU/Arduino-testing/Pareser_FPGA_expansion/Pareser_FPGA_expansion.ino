#include <Wire.h>
#include <SPI.h>
#include <Adafruit_MCP4728.h>
#include "hardware/gpio.h" // Required for gpio_get_all() on Pi Pico

Adafruit_MCP4728 mcp4728;

// ======================= PIN DEFINITIONS =======================
// Channel 1 Control Pins
const int CH1_AC_DC_PIN = 6;
const int CH1_ATTEN_PIN = 7;

// Channel 2 Control Pins
const int CH2_AC_DC_PIN = 8;
const int CH2_ATTEN_PIN = 9;

// AD9288 ADC Control Pins
const int ADC_S1_PIN = 10;
const int ADC_S2_PIN = 11;

// FPGA Control Pins
const int FPGA_CS_PIN = 17;
const int FPGA_RD_CLK_PIN = 14;
const int FPGA_READY_IN_PIN = 15;
// Note: FPGA Parallel Data [7:0] MUST be physically wired to Pico GPIO 0 through 7!

// ======================= I2C ADDRESSES =======================
const uint8_t DIGIPOT1_ADDR = 0x2E; 
const uint8_t DIGIPOT2_ADDR = 0x2F; 

// ======================= CONSTANTS & GLOBALS =======================
const float DAC_VREF = 2.048; 
const float DAC_MAX_VAL = 4095.0;

float ch1_cal_offset = 0.0;
float ch2_cal_offset = 0.0;

// FPGA Trigger State variables
uint8_t fpga_trigger_edge = 0;   // 0 = Rising, 1 = Falling
uint8_t fpga_trigger_source = 0; // 0 = Channel 1, 1 = Channel 2

String inputString = "";
bool stringComplete = false;

void setup() {
  // Force Raspberry Pi Pico SMPS into Power-PWM mode
  pinMode(23, OUTPUT);
  digitalWrite(23, HIGH);

  Serial.begin(115200);
  Wire.begin();
  SPI.begin();

  // Initialize Analog/Frontend Pins
  pinMode(CH1_AC_DC_PIN, OUTPUT);
  pinMode(CH1_ATTEN_PIN, OUTPUT);
  pinMode(CH2_AC_DC_PIN, OUTPUT);
  pinMode(CH2_ATTEN_PIN, OUTPUT);
  pinMode(ADC_S1_PIN, OUTPUT);
  pinMode(ADC_S2_PIN, OUTPUT);

  // Initialize FPGA Interface Pins
  pinMode(FPGA_CS_PIN, OUTPUT);
  pinMode(FPGA_RD_CLK_PIN, OUTPUT);
  pinMode(FPGA_READY_IN_PIN, INPUT);
  
  digitalWrite(FPGA_CS_PIN, HIGH);
  digitalWrite(FPGA_RD_CLK_PIN, LOW);

  // Set GPIO 0-7 as inputs for the 8-bit parallel bus
  for(int i = 0; i <= 7; i++) {
    pinMode(i, INPUT);
  }

  // Set Default States
  digitalWrite(CH1_AC_DC_PIN, LOW); 
  digitalWrite(CH1_ATTEN_PIN, LOW); 
  digitalWrite(CH2_AC_DC_PIN, LOW);
  digitalWrite(CH2_ATTEN_PIN, LOW);
  setAdcMode(0, 0); 

  // Initialize MCP4728
  if (!mcp4728.begin()) {
    Serial.println("ERR: MCP4728 Not Found");
    while (1) { delay(10); Serial.println("ERR: NO DAC");}
  }
  
  mcp4728.setChannelValue(MCP4728_CHANNEL_A, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_B, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_C, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_D, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);

  inputString.reserve(128);
  Serial.println("SYS: READY");
}

void loop() {
  if (stringComplete) {
    inputString.trim();
    inputString.toUpperCase();
    processCommand(inputString);
    
    inputString = "";
    stringComplete = false;
  }
}

void serialEvent() {
  while (Serial.available()) {
    char inChar = (char)Serial.read();
    inputString += inChar;
    if (inChar == '\n' || inChar == '\r') {
      stringComplete = true;
    }
  }
}

// ======================= COMMAND PARSER =======================
void processCommand(String cmd) {
  if (cmd.length() == 0) return;

  int spaceIndex = cmd.indexOf(' ');
  String header = (spaceIndex != -1) ? cmd.substring(0, spaceIndex) : cmd;
  String param = (spaceIndex != -1) ? cmd.substring(spaceIndex + 1) : "";

  // Frontend Commands
  if (header == "CHAN1:OFFSET") setOffset(1, param.toFloat());
  else if (header == "CHAN2:OFFSET") setOffset(2, param.toFloat());
  else if (header == "CHAN1:GAIN") setGain(1, param.toFloat());
  else if (header == "CHAN2:GAIN") setGain(2, param.toFloat());
  else if (header == "CHAN1:COUP") { digitalWrite(CH1_AC_DC_PIN, (param == "AC") ? HIGH : LOW); Serial.println("OK"); }
  else if (header == "CHAN2:COUP") { digitalWrite(CH2_AC_DC_PIN, (param == "AC") ? HIGH : LOW); Serial.println("OK"); }
  else if (header == "CHAN1:ATTEN") { digitalWrite(CH1_ATTEN_PIN, (param == "10") ? HIGH : LOW); Serial.println("OK"); }
  else if (header == "CHAN2:ATTEN") { digitalWrite(CH2_ATTEN_PIN, (param == "10") ? HIGH : LOW); Serial.println("OK"); }
  else if (header == "CHAN1:DIGIPOT") setDigipot(DIGIPOT1_ADDR, param.toInt());
  else if (header == "CHAN2:DIGIPOT") setDigipot(DIGIPOT2_ADDR, param.toInt());
  else if (header == "ADC:MODE") {
    if (param == "STANDBY_ALL") setAdcMode(0, 0);
    else if (param == "STANDBY_B") setAdcMode(0, 1);
    else if (param == "NORMAL") setAdcMode(1, 0);
    else if (param == "ALIGN") setAdcMode(1, 1);
    else Serial.println("ERR: Invalid ADC Mode");
  } 
  
  // FPGA Commands
  else if (header == "FPGA:TRIGLEVEL") { setFpgaReg(0x01, param.toInt()); Serial.println("OK"); }
  else if (header == "FPGA:PRETRIG") { setFpgaReg(0x02, param.toInt()); Serial.println("OK"); }
  else if (header == "FPGA:DECIM") { setFpgaDecimation(param.toInt()); Serial.println("OK"); }
  else if (header == "FPGA:EDGE") { fpga_trigger_edge = (param == "FALLING") ? 1 : 0; Serial.println("OK"); }
  else if (header == "FPGA:SOURCE") { fpga_trigger_source = (param == "CH2") ? 1 : 0; Serial.println("OK"); }
  else if (header == "ACQ:RUN") {
    captureAndPlot(); // Blocks until triggered or timeout
  }
  else {
    Serial.println("ERR: Unknown Command");
  }
}

// ======================= FPGA CONTROL =======================

// Transmits a 16-bit payload (Address + Data) to the FPGA via SPI
void setFpgaReg(uint8_t addr, uint8_t data) {
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
  digitalWrite(FPGA_CS_PIN, LOW);
  SPI.transfer(addr);
  SPI.transfer(data);
  digitalWrite(FPGA_CS_PIN, HIGH);
  SPI.endTransaction();
}

// Splits a 24-bit integer into three 8-bit SPI registers
void setFpgaDecimation(uint32_t val) {
  setFpgaReg(0x03, val & 0xFF);
  setFpgaReg(0x04, (val >> 8) & 0xFF);
  setFpgaReg(0x05, (val >> 16) & 0xFF);
}

// Reads 1 byte from the parallel bus and toggles the clock
inline uint8_t readFpgaByte() {
  uint8_t val = gpio_get_all() & 0xFF; // Fetch GPIO 0-7 all at once
  gpio_put(FPGA_RD_CLK_PIN, 1);
  __asm volatile ("nop\n");            // Tiny setup/hold delay
  gpio_put(FPGA_RD_CLK_PIN, 0);
  return val;
}

// Arms the FPGA, waits for capture, and dumps formatted ASCII for Serial Plotter
void captureAndPlot() {
  // 1. Force STOP to reset state machine
  setFpgaReg(0x00, 0x00);
  
  // 2. Compile Control Register 0x00 and Arm (Run = Bit 0)
  uint8_t ctrl = 0x01 | (fpga_trigger_edge << 1) | (fpga_trigger_source << 2);
  setFpgaReg(0x00, ctrl);

  // 3. Wait for Hardware Trigger with Timeout
  unsigned long start_ms = millis();
  while(digitalRead(FPGA_READY_IN_PIN) == LOW) {
    if (millis() - start_ms > 2000) {
      setFpgaReg(0x00, 0x00); // Abort
      Serial.println("ERR: Trigger Timeout");
      return;
    }
  }

  // 4. Parallel Read Sequence
  uint8_t ch1_buffer[512];
  uint8_t ch2_buffer[512];

  // FPGA outputs 512 bytes for CH1, then 512 for CH2.
  for(int i = 0; i < 512; i++) ch1_buffer[i] = readFpgaByte();
  for(int i = 0; i < 512; i++) ch2_buffer[i] = readFpgaByte();

  // 5. Blast ASCII to PC (Arduino Serial Plotter format)
  // Format: "Val1,Val2\n"
  for(int i = 0; i < 512; i++) {
    Serial.print(ch1_buffer[i]);
    Serial.print(",");
    Serial.println(ch2_buffer[i]);
  }
}

// ======================= FRONTEND HARDWARE CONTROL =======================

void setOffset(int channel, float targetVoltage) {
  if (targetVoltage < -5.0) targetVoltage = -5.0;
  if (targetVoltage > 5.0) targetVoltage = 5.0;

  float dacVoltage = (targetVoltage + 5.0) / 10.0 * 2.0; 
  uint16_t dacCode = (uint16_t)((dacVoltage / DAC_VREF) * DAC_MAX_VAL);

  if (channel == 1) mcp4728.setChannelValue(MCP4728_CHANNEL_A, dacCode);
  else mcp4728.setChannelValue(MCP4728_CHANNEL_C, dacCode);
  
  Serial.println("OK");
}

void setGain(int channel, float target_dB) {
  if (target_dB < 0.0) target_dB = 0.0;
  if (target_dB > 50.0) target_dB = 50.0;

  float dacVoltage = target_dB * 0.030; // 30mV per dB
  uint16_t dacCode = (uint16_t)((dacVoltage / DAC_VREF) * DAC_MAX_VAL);

  if (channel == 1) mcp4728.setChannelValue(MCP4728_CHANNEL_B, dacCode);
  else mcp4728.setChannelValue(MCP4728_CHANNEL_D, dacCode);
  
  Serial.println("OK");
}

void setDigipot(uint8_t address, int value) {
  if (value < 0) value = 0;
  if (value > 255) value = 255;

  Wire.beginTransmission(address);
  Wire.write(0x00); 
  Wire.write(value & 0xFF);
  byte error = Wire.endTransmission();
  
  if (error == 0) Serial.println("OK");
  else Serial.println("ERR: Digipot I2C failure");
}

void setAdcMode(uint8_t s1, uint8_t s2) {
  digitalWrite(ADC_S1_PIN, s1 ? HIGH : LOW);
  digitalWrite(ADC_S2_PIN, s2 ? HIGH : LOW);
  Serial.println("OK");
}