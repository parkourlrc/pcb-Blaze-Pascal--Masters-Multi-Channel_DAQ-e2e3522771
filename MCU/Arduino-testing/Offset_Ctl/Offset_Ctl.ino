#include <Wire.h>

// I2C Addresses
#define DAC_ADDR 0x60
#define POT0_ADDR 0x2E  // A0 = 0
#define POT1_ADDR 0x2F  // A0 = 1

void setup() {
  Wire.begin();
  Serial.begin(9600);
  Serial.println("System Ready. Format: [device] [value]");
  Serial.println("Examples: 'dac1 2048', 'pot0 127'");
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil(' ');
    int val = Serial.parseInt();

    if (cmd.startsWith("dac")) {
      // Channels 1-4 mapped to MCP4728 sequence
      int channel = cmd.substring(3).toInt() - 1; 
      if (channel >= 0 && channel <= 3) {
        writeDAC(channel, val);
      }
    } 
    else if (cmd.startsWith("pot")) {
      int potNum = cmd.substring(3).toInt();
      if (potNum == 0) writePot(POT0_ADDR, val);
      else if (potNum == 1) writePot(POT1_ADDR, val);
    }
  }
}

// MCP4728 Single Channel Write (Fast Mode)
// val: 0 to 4095
void writeDAC(byte channel, int val) {
  // Command: 0101 1xxx (Single Write to a specific channel)
  // We use 0x58 (01011000) shifted for channel
  byte cmdByte = 0x58 | (channel << 1);
  
  Wire.beginTransmission(DAC_ADDR);
  Wire.write(cmdByte);
  Wire.write((val >> 8) & 0x0F); // High 4 bits (using internal VRef/Gain defaults)
  Wire.write(val & 0xFF);        // Low 8 bits
  Wire.endTransmission();
  
  Serial.print("DAC Channel "); Serial.print(channel + 1);
  Serial.print(" set to "); Serial.println(val);
}

// MCP4531 Write
// val: 0 to 128
void writePot(byte addr, int val) {
  Wire.beginTransmission(addr);
  Wire.write(0x00); // Control byte: Write to Volatile Wiper 0
  Wire.write(val & 0xFF); 
  Wire.endTransmission();
  
  Serial.print("Pot at "); Serial.print(addr, HEX);
  Serial.print(" set to "); Serial.println(val);
}