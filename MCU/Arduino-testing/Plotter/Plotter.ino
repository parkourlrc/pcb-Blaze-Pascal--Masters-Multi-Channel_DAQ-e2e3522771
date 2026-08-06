#include <Wire.h>
#include <Adafruit_MCP4728.h>

Adafruit_MCP4728 mcp4728;

// ======================= PIN DEFINITIONS =======================
// Parallel Read Bus: GPIO 0 to 7 implicitly reserved via direct register masking

// Analog Frontend Relay Controls
const int CH1_AC_DC_PIN = 8;
const int CH1_ATTEN_PIN = 9;
const int CH2_AC_DC_PIN = 10;
const int CH2_ATTEN_PIN = 11;

// AD9288 ADC Hardware Control Pins
const int ADC_S1_PIN = 14;
const int ADC_S2_PIN = 15;

// FPGA Control Bus (Manual Bit-Banged SPI & Trigger Control)
const int SPI_CS_PIN   = 17;
const int SPI_SCK_PIN  = 18;
const int SPI_MOSI_PIN = 19;
const int READY_IN_PIN = 20;
const int RD_CLK_PIN   = 21;

// ======================= CONSTANTS & GLOBALS =======================
const float DAC_VREF = 2.048; 
const float DAC_MAX_VAL = 4095.0;

// FPGA Control Variables
uint8_t fpga_edge = 0;        
uint8_t fpga_source = 0;      
uint8_t fpga_trig_level = 128;
uint8_t fpga_pre_trigger = 128;
uint32_t fpga_decimation = 0; 

// UART Command Buffers
String inputString = "";
bool stringComplete = false;

void setup() {
  // Pin 23 handles board power rail routing or internal system validation
  pinMode(23, OUTPUT);
  digitalWrite(23, HIGH);

  Serial.begin(115200);

  // Initialize Relocated I2C1 Bus to prevent collisions with the frontend pins
  Wire1.setSDA(26);
  Wire1.setSCL(27);
  Wire1.begin();

  // Initialize Parallel Input Bus (GPIO 0 - 7)
  for (int i = 0; i <= 7; i++) {
    pinMode(i, INPUT);
  }

  // Initialize Front-end Control Output Pins
  pinMode(CH1_AC_DC_PIN, OUTPUT);  digitalWrite(CH1_AC_DC_PIN, LOW);
  pinMode(CH1_ATTEN_PIN, OUTPUT);  digitalWrite(CH1_ATTEN_PIN, LOW);
  pinMode(CH2_AC_DC_PIN, OUTPUT);  digitalWrite(CH2_AC_DC_PIN, LOW);
  pinMode(CH2_ATTEN_PIN, OUTPUT);  digitalWrite(CH2_ATTEN_PIN, LOW);
  pinMode(ADC_S1_PIN, OUTPUT);     digitalWrite(ADC_S1_PIN, LOW);
  pinMode(ADC_S2_PIN, OUTPUT);     digitalWrite(ADC_S2_PIN, LOW);

  // Initialize Manual Bit-Banged SPI and Control Pins
  pinMode(SPI_CS_PIN, OUTPUT);    digitalWrite(SPI_CS_PIN, HIGH);
  pinMode(SPI_SCK_PIN, OUTPUT);   digitalWrite(SPI_SCK_PIN, LOW); // SPI Mode 0 Default
  pinMode(SPI_MOSI_PIN, OUTPUT);  digitalWrite(SPI_MOSI_PIN, LOW);
  pinMode(RD_CLK_PIN, OUTPUT);    digitalWrite(RD_CLK_PIN, LOW);
  pinMode(READY_IN_PIN, INPUT);

  // Initialize Calibration DAC using relocated Wire1 instance
  if (!mcp4728.begin(0x60, &Wire1)) { // Adjusted to standard default I2C address for MCP4728
    Serial.println("ERR: MCP4728 Not Found");
    while (1) { delay(10); } 
  }
  
  // Set default offsets/biases to midpoint references safely
  mcp4728.setChannelValue(MCP4728_CHANNEL_A, 2048, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_B, 2048, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_C, 2048, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
  mcp4728.setChannelValue(MCP4728_CHANNEL_D, 2048, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);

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
    if (inChar == '\n' || inChar == '\r') stringComplete = true;
  }
}

// ======================= COMMAND PARSER =======================
void processCommand(String cmd) {
  if (cmd.length() == 0) return;

  int spaceIndex = cmd.indexOf(' ');
  String header = (spaceIndex != -1) ? cmd.substring(0, spaceIndex) : cmd;
  String param = (spaceIndex != -1) ? cmd.substring(spaceIndex + 1) : "";

  // --- RESTORED ANALOG FRONTEND COMMANDS ---
  if (header == "FE:CH1:ACDC") {
    digitalWrite(CH1_AC_DC_PIN, param.toInt() ? HIGH : LOW);
    Serial.println("OK");
  } else if (header == "FE:CH1:ATTEN") {
    digitalWrite(CH1_ATTEN_PIN, param.toInt() ? HIGH : LOW);
    Serial.println("OK");
  } else if (header == "FE:CH2:ACDC") {
    digitalWrite(CH2_AC_DC_PIN, param.toInt() ? HIGH : LOW);
    Serial.println("OK");
  } else if (header == "FE:CH2:ATTEN") {
    digitalWrite(CH2_ATTEN_PIN, param.toInt() ? HIGH : LOW);
    Serial.println("OK");
  } else if (header == "FE:ADC:S1") {
    digitalWrite(ADC_S1_PIN, param.toInt() ? HIGH : LOW);
    Serial.println("OK");
  } else if (header == "FE:ADC:S2") {
    digitalWrite(ADC_S2_PIN, param.toInt() ? HIGH : LOW);
    Serial.println("OK");
  }
  
  // --- CALIBRATION DAC (MCP4728) COMMANDS ---
  else if (header == "FE:DAC:SET") {
    int commaIndex = param.indexOf(',');
    if(commaIndex != -1) {
      String chStr = param.substring(0, commaIndex);
      int val = param.substring(commaIndex + 1).toInt();
      val = constrin(val, 0, 4095);
      
      MCP4728_channel_t targetCh = MCP4728_CHANNEL_A;
      if(chStr == "B") targetCh = MCP4728_CHANNEL_B;
      if(chStr == "C") targetCh = MCP4728_CHANNEL_C;
      if(chStr == "D") targetCh = MCP4728_CHANNEL_D;
      
      mcp4728.setChannelValue(targetCh, val, MCP4728_VREF_INTERNAL, MCP4728_GAIN_1X);
      Serial.println("OK");
    } else {
      Serial.println("ERR: Invalid DAC Format (Use: FE:DAC:SET A,2048)");
    }
  }

  // --- FPGA REGISTER CONFIGURATION COMMANDS ---
  else if (header == "FPGA:TRIGLEVEL") {
    fpga_trig_level = constrin(param.toInt(), 0, 255);
    Serial.println("OK");
  } else if (header == "FPGA:PRETRIG") {
    fpga_pre_trigger = constrin(param.toInt(), 0, 255);
    Serial.println("OK");
  } else if (header == "FPGA:DECIMATION") {
    fpga_decimation = constrin(param.toInt(), 0, 16777215); 
    Serial.println("OK");
  } else if (header == "FPGA:EDGE") {
    fpga_edge = (param == "FALLING") ? 1 : 0;
    Serial.println("OK");
  } else if (header == "FPGA:SOURCE") {
    fpga_source = (param == "CHAN2") ? 1 : 0;
    Serial.println("OK");
  } 
  
  // --- CORE EXECUTION TRIGGER ---
  else if (header == "FPGA:CAPTURE") {
    executeFpgaCapture();
  } else {
    Serial.println("ERR: Unknown Command");
  }
}

long constrin(long val, long minV, long maxV) {
  if (val < minV) return minV;
  if (val > maxV) return maxV;
  return val;
}

// ======================= HARDWARE CONTROL =======================

void writeFpgaRegister(uint8_t address, uint8_t data) {
  uint16_t payload = (address << 8) | data;
  
  digitalWrite(SPI_CS_PIN, LOW);
  delayMicroseconds(1);
  
  // 16-Bit Transaction Loop (MSB First)
  for (int i = 15; i >= 0; i--) {
    digitalWrite(SPI_MOSI_PIN, (payload & (1 << i)) ? HIGH : LOW);
    delayMicroseconds(1); 
    
    digitalWrite(SPI_SCK_PIN, HIGH);
    delayMicroseconds(1);
    
    digitalWrite(SPI_SCK_PIN, LOW);
  }
  
  delayMicroseconds(1);
  digitalWrite(SPI_CS_PIN, HIGH);
}

void executeFpgaCapture() {
  // Step 1: Configure & Arm FPGA Registers via clean Bit-Banged interface
  writeFpgaRegister(0x00, 0x00); // Clear any old capture states
  writeFpgaRegister(0x01, fpga_trig_level);
  writeFpgaRegister(0x02, fpga_pre_trigger);
  writeFpgaRegister(0x03, (uint8_t)(fpga_decimation & 0xFF));
  writeFpgaRegister(0x04, (uint8_t)((fpga_decimation >> 8) & 0xFF));
  writeFpgaRegister(0x05, (uint8_t)((fpga_decimation >> 16) & 0xFF));
  
  uint8_t ctrlPayload = 0x01; // Arm bit set
  ctrlPayload |= (fpga_edge << 1);
  ctrlPayload |= (fpga_source << 2);
  writeFpgaRegister(0x00, ctrlPayload); // FPGA IS ARMED AND SEARCHING!

  // Step 2: Block until Hardware Trigger completes
  unsigned long startWait = millis();
  bool triggered = false;
  
  while (millis() - startWait < 4000) { // Extended 4s timeout for real signal capture
    if (digitalRead(READY_IN_PIN) == HIGH) {
      triggered = true;
      break;
    }
  }

  if (!triggered) {
    writeFpgaRegister(0x00, 0x00); // Force disarm safely
    Serial.println("ERR: Hardware Trigger Timeout");
    return;
  }

  // Step 3: Fast Parallel Memory Block Read Sequence
  uint8_t wave_buffer[1024];
  
  noInterrupts();
  for(int i = 0; i < 1024; i++) {
    // Read the stable byte directly off pins GP0-GP7
    wave_buffer[i] = (uint8_t)(gpio_get_all() & 0xFF); 
    
    // Toggle the independent memory read clock to advance the address matrix pointers
    digitalWrite(RD_CLK_PIN, HIGH);
    delayMicroseconds(1); 
    digitalWrite(RD_CLK_PIN, LOW);
    delayMicroseconds(1); 
  }
  interrupts();

  // Step 4: Stream raw byte block down to Python visualization script
  Serial.write(wave_buffer, 1024);
}