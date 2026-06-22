#include <Wire.h>
#include <Adafruit_MCP4728.h>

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

// ======================= I2C ADDRESSES =======================
// Default MCP4551 Addresses (Adjust according to your A0, A1, A2 pins)
const uint8_t DIGIPOT1_ADDR = 0x2E; // Channel 1 Digipot
const uint8_t DIGIPOT2_ADDR = 0x2F; // Channel 2 Digipot

// ======================= CONSTANTS =======================
// MCP4728 Internal Reference is 2.048V
const float DAC_VREF = 2.048; 
const float DAC_MAX_VAL = 4095.0;

// Software calibration offsets to null out op-amp errors
float ch1_cal_offset = 0.0;
float ch2_cal_offset = 0.0;

// UART Buffer
String inputString = "";
bool stringComplete = false;

void setup() {

  // Force Raspberry Pi Pico SMPS into Power-PWM mode (forces 1.5MHz fixed switching)
  pinMode(23, OUTPUT);
  digitalWrite(23, HIGH);

  Serial.begin(115200);
  Wire.begin();

  // Initialize Pins
  pinMode(CH1_AC_DC_PIN, OUTPUT);
  pinMode(CH1_ATTEN_PIN, OUTPUT);
  pinMode(CH2_AC_DC_PIN, OUTPUT);
  pinMode(CH2_ATTEN_PIN, OUTPUT);
  pinMode(ADC_S1_PIN, OUTPUT);
  pinMode(ADC_S2_PIN, OUTPUT);

  // Set Default States
  digitalWrite(CH1_AC_DC_PIN, LOW); // Assume LOW = DC
  digitalWrite(CH1_ATTEN_PIN, LOW); // Assume LOW = 1:1
  digitalWrite(CH2_AC_DC_PIN, LOW);
  digitalWrite(CH2_ATTEN_PIN, LOW);
  setAdcMode(0, 0); // Both channels off default

  // Initialize MCP4728
  if (!mcp4728.begin()) {
    Serial.println("ERR: MCP4728 Not Found");
    while (1) { delay(10); Serial.println("ERR: NO DAC");} // Halt if DAC not found
  }
  
  // Set DAC to use Internal 2.048V Reference for accuracy
  mcp4728.setChannelValue(MCP4728_CHANNEL_A, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_B, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_C, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_D, 0, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);

  inputString.reserve(128);
  Serial.println("SYS: READY");
}

void loop() {
  // Read incoming SCPI-like UART commands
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

  // Example SCPI commands:
  // CHAN1:OFFSET 2.5
  // CHAN2:GAIN 20.0
  // CHAN1:COUP AC
  // CHAN1:ATTEN 10
  // CHAN1:DIGIPOT 128
  // ADC:MODE NORMAL

  int spaceIndex = cmd.indexOf(' ');
  String header = (spaceIndex != -1) ? cmd.substring(0, spaceIndex) : cmd;
  String param = (spaceIndex != -1) ? cmd.substring(spaceIndex + 1) : "";

  if (header == "CHAN1:OFFSET") {
    setOffset(1, param.toFloat());
  } else if (header == "CHAN2:OFFSET") {
    setOffset(2, param.toFloat());
  } else if (header == "CHAN1:GAIN") {
    setGain(1, param.toFloat());
  } else if (header == "CHAN2:GAIN") {
    setGain(2, param.toFloat());
  } else if (header == "CHAN1:COUP") {
    digitalWrite(CH1_AC_DC_PIN, (param == "AC") ? HIGH : LOW);
    Serial.println("OK");
  } else if (header == "CHAN2:COUP") {
    digitalWrite(CH2_AC_DC_PIN, (param == "AC") ? HIGH : LOW);
    Serial.println("OK");
  } else if (header == "CHAN1:ATTEN") {
    digitalWrite(CH1_ATTEN_PIN, (param == "10") ? HIGH : LOW);
    Serial.println("OK");
  } else if (header == "CHAN2:ATTEN") {
    digitalWrite(CH2_ATTEN_PIN, (param == "10") ? HIGH : LOW);
    Serial.println("OK");
  } else if (header == "CHAN1:DIGIPOT") {
    setDigipot(DIGIPOT1_ADDR, param.toInt());
  } else if (header == "CHAN2:DIGIPOT") {
    setDigipot(DIGIPOT2_ADDR, param.toInt());
  } else if (header == "ADC:MODE") {
    if (param == "STANDBY_ALL") setAdcMode(0, 0);
    else if (param == "STANDBY_B") setAdcMode(0, 1);
    else if (param == "NORMAL") setAdcMode(1, 0);
    else if (param == "ALIGN") setAdcMode(1, 1);
    else Serial.println("ERR: Invalid ADC Mode");
  } else {
    Serial.println("ERR: Unknown Command");
  }
}

// ======================= HARDWARE CONTROL =======================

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