#include <Wire.h>
#include <Adafruit_MCP4728.h>
#include "hardware/gpio.h"

Adafruit_MCP4728 mcp4728;

// ======================= PIN DEFINITIONS =======================
// Analog Frontend Control Pins
const int CH1_AC_DC_PIN = 6;
const int CH1_ATTEN_PIN = 7;
const int CH2_AC_DC_PIN = 8;
const int CH2_ATTEN_PIN = 9;
const int ADC_S1_PIN = 10;
const int ADC_S2_PIN = 11;

// FPGA Control Pins
const int SPI_CS_PIN   = 2;
const int SPI_SCK_PIN  = 3;
const int SPI_MOSI_PIN = 4;
const int FPGA_RD_CLK  = 5;
const int FPGA_READY   = 15;

// FPGA 8-Bit Data Bus Base (Uses GPIO 16 through 23)
const int FPGA_DATA_BASE = 16; 

// ======================= CONSTANTS =======================
const uint8_t DIGIPOT1_ADDR = 0x2E; 
const uint8_t DIGIPOT2_ADDR = 0x2F; 
const float DAC_VREF = 2.048; 
const float DAC_MAX_VAL = 4095.0;

String inputString = "";
bool stringComplete = false;

// ======================= FPGA SPI BIT-BANG =======================
void fpga_spi_write(uint8_t addr, uint8_t data) {
  uint16_t payload = (addr << 8) | data;
  
  digitalWrite(SPI_CS_PIN, LOW);
  delayMicroseconds(1); 
  
  for (int i = 15; i >= 0; i--) {
    digitalWrite(SPI_MOSI_PIN, (payload >> i) & 1);
    digitalWrite(SPI_SCK_PIN, HIGH);
    __asm volatile ("nop\n"); 
    digitalWrite(SPI_SCK_PIN, LOW);
  }
  
  digitalWrite(SPI_CS_PIN, HIGH);
  delayMicroseconds(2); 
}

// ======================= SETUP =======================
void setup() {
  pinMode(23, OUTPUT);
  digitalWrite(23, HIGH); // Force SMPS into PWM mode

  Serial.begin(115200);
  Wire.begin();

  // Initialize Frontend Pins
  pinMode(CH1_AC_DC_PIN, OUTPUT); pinMode(CH1_ATTEN_PIN, OUTPUT);
  pinMode(CH2_AC_DC_PIN, OUTPUT); pinMode(CH2_ATTEN_PIN, OUTPUT);
  pinMode(ADC_S1_PIN, OUTPUT);    pinMode(ADC_S2_PIN, OUTPUT);

  // Initialize FPGA Pins
  pinMode(SPI_CS_PIN, OUTPUT);   digitalWrite(SPI_CS_PIN, HIGH);
  pinMode(SPI_SCK_PIN, OUTPUT);  digitalWrite(SPI_SCK_PIN, LOW);
  pinMode(SPI_MOSI_PIN, OUTPUT); digitalWrite(SPI_MOSI_PIN, LOW);
  pinMode(FPGA_RD_CLK, OUTPUT);  digitalWrite(FPGA_RD_CLK, LOW);
  pinMode(FPGA_READY, INPUT);

  for(int i=0; i<8; i++) {
      pinMode(FPGA_DATA_BASE + i, INPUT);
  }

  // Initialize DAC
  if (!mcp4728.begin()) {
    Serial.println("ERR: MCP4728 Not Found");
    while (1) { delay(10); } 
  }
  
  mcp4728.setChannelValue(MCP4728_CHANNEL_A, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_B, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_C, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_D, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);

  inputString.reserve(128);
  
  // Ensure FPGA is stopped
  fpga_spi_write(0x00, 0x00);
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

  // -- Frontend Commands --
  if (header == "CHAN1:OFFSET") { setOffset(1, param.toFloat()); }
  else if (header == "CHAN2:OFFSET") { setOffset(2, param.toFloat()); }
  else if (header == "CHAN1:GAIN") { setGain(1, param.toFloat()); }
  else if (header == "CHAN2:GAIN") { setGain(2, param.toFloat()); }
  else if (header == "ADC:MODE") {
    if (param == "STANDBY_ALL") setAdcMode(0, 0);
    else if (param == "NORMAL") setAdcMode(1, 0);
  }
  
  // -- FPGA DAQ Commands --
  else if (header == "DAQ:TRIG:LEV") {
    fpga_spi_write(0x01, param.toInt());
    Serial.println("OK");
  } 
  else if (header == "DAQ:TRIG:POS") {
    fpga_spi_write(0x02, param.toInt());
    Serial.println("OK");
  } 
  else if (header == "DAQ:TIMEBASE") {
    uint32_t decim = param.toInt();
    fpga_spi_write(0x03, decim & 0xFF);
    fpga_spi_write(0x04, (decim >> 8) & 0xFF);
    fpga_spi_write(0x05, (decim >> 16) & 0xFF);
    Serial.println("OK");
  } 
  else if (header == "DAQ:ARM") {
    // Expected param format: <Edge 0|1>,<Source 0|1> e.g., "0,0"
    int edge = param.substring(0,1).toInt();
    int src = param.substring(2,3).toInt();
    uint8_t run_cmd = 0x01 | (edge << 1) | (src << 2);
    fpga_spi_write(0x00, run_cmd);
    Serial.println("OK");
  } 
  else if (header == "DAQ:STOP") {
    fpga_spi_write(0x00, 0x00);
    Serial.println("OK");
  }
  else if (header == "DAQ:DATA?") {
    fetchFpgaData();
  } 
  else {
    Serial.println("ERR: Unknown Command");
  }
}

// ======================= FPGA DATA EXTRACTOR =======================
void fetchFpgaData() {
  // 1. Wait for FPGA to trigger with a 2-second timeout
  uint32_t start_time = millis();
  while(digitalRead(FPGA_READY) == LOW) {
      if (millis() - start_time > 2000) {
          fpga_spi_write(0x00, 0x00); // Abort capture
          Serial.println("ERR: TRIGGER TIMEOUT");
          return;
      }
  }

  // 2. High-Speed hardware register read (1024 bytes)
  uint8_t buffer[1024];
  for(int i = 0; i < 1024; i++) {
      // Shift the 32-bit GPIO register down so our 8 pins are at the bottom, then mask
      buffer[i] = (sio_hw->gpio_in >> FPGA_DATA_BASE) & 0xFF;
      
      // Pulse Clock High then Low using direct hardware registers (1 cycle each)
      sio_hw->gpio_set = (1 << FPGA_RD_CLK);
      __asm volatile ("nop\n"); 
      sio_hw->gpio_clr = (1 << FPGA_RD_CLK);
  }

  // 3. Blast raw binary back to PC
  Serial.write(buffer, 1024);
  
  // Note: We do NOT print \n or OK here, because it would corrupt the binary stream!
}

// ======================= HARDWARE CONTROL (Unchanged) =======================
// Sets the DC offset DAC. Assumes mapping: DAC 0-2V -> Output -5V to +5V
void setOffset(int channel, float targetVoltage) {
  // Limit bounds to +/- 5V
  if (targetVoltage < -5.0) targetVoltage = -5.0;
  if (targetVoltage > 5.0) targetVoltage = 5.0;

  // Map -5V...+5V to 0.0V...2.0V
  float dacVoltage = (targetVoltage + 5.0) / 10.0 * 2.0; 
  
  uint16_t dacCode = (uint16_t)((dacVoltage / DAC_VREF) * DAC_MAX_VAL);

  if (channel == 1) {
    mcp4728.setChannelValue(MCP4728_CHANNEL_A, dacCode);
  } else {
    mcp4728.setChannelValue(MCP4728_CHANNEL_C, dacCode);
  }
  Serial.println("OK");
}

// Sets the AD8330 gain. Vdbs ranges 0 to 1.5V (30mV / dB)
void setGain(int channel, float target_dB) {
  // Restrict to AD8330 linear-in-dB limits (0 to 50 dB)
  if (target_dB < 0.0) target_dB = 0.0;
  if (target_dB > 50.0) target_dB = 50.0;

  // Calculate required Vdbs voltage
  float dacVoltage = target_dB * 0.030; // 30mV per dB
  
  uint16_t dacCode = (uint16_t)((dacVoltage / DAC_VREF) * DAC_MAX_VAL);

  if (channel == 1) {
    mcp4728.setChannelValue(MCP4728_CHANNEL_B, dacCode);
  } else {
    mcp4728.setChannelValue(MCP4728_CHANNEL_D, dacCode);
  }
  Serial.println("OK");
}

// Write to MCP4551 volatile wiper (0 to 255)
void setDigipot(uint8_t address, int value) {
  if (value < 0) value = 0;
  if (value > 255) value = 255;

  Wire.beginTransmission(address);
  // Command byte format: Memory Address (4 bits) | Command (2 bits) | unused (2 bits)
  // Volatile Wiper 0 Address = 0x00. Write Command = 0x00. 
  Wire.write(0x00); 
  Wire.write(value & 0xFF);
  byte error = Wire.endTransmission();
  
  if (error == 0) {
    Serial.println("OK");
  } else {
    Serial.println("ERR: Digipot I2C failure");
  }
}

// Sets AD9288 S1 and S2 Pins based on the provided truth table
void setAdcMode(uint8_t s1, uint8_t s2) {
  digitalWrite(ADC_S1_PIN, s1 ? HIGH : LOW);
  digitalWrite(ADC_S2_PIN, s2 ? HIGH : LOW);
  Serial.println("OK");
}