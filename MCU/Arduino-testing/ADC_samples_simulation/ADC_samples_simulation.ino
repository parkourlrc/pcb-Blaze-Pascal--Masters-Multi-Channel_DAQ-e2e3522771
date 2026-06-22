#include <Arduino.h>
#include "hardware/pio.h"
#include "hardware/clocks.h"

// --- Hardware Pin Definitions ---
// SPI Pins
#define SPI_CS   10
#define SPI_SCK  11
#define SPI_MOSI 12

// ADC Emulator Pins
#define CLK_PIN       14
#define DATA_PIN_BASE 0  // Uses 8 consecutive GPIOs: 0 through 7

// --- PIO State Machine Assembly ---
// Assembly logic:
// wrap_target:
//   mov pins, ~X   side 0  ; Output inverse of X to pins, drop clock LOW (falling edge)
//   jmp X--, 0     side 1  ; Jump to 0 (wrap), decrement X, pull clock HIGH (rising edge)
// 
// Math trick: X starts at 0. ~0 = 255. X-- makes X = -1. ~(-1) = 0. 
// Next loop ~(-2) = 1, etc. This natively creates a 0-255 sawtooth wave!
uint16_t adc_emu_instructions[] = {
    0xA009, // mov pins, ~X side 0
    0x1040  // jmp X--, 0   side 1
};

struct pio_program adc_emu_program = {
    .instructions = adc_emu_instructions,
    .length = 2,
    .origin = -1
};

// --- SPI Bit-Bang Function ---
void send_spi_command(uint16_t payload) {
    digitalWrite(SPI_CS, LOW);
    delayMicroseconds(10); // Brief setup time
    
    // Shift 16 bits, MSB first
    for (int i = 15; i >= 0; i--) {
        digitalWrite(SPI_MOSI, (payload >> i) & 1);
        
        // Toggle SCK: High then Low
        digitalWrite(SPI_SCK, HIGH);
        delayMicroseconds(10); // Adjust for speed if necessary (1us is safe)
        digitalWrite(SPI_SCK, LOW);
        delayMicroseconds(10);
    }
    
    digitalWrite(SPI_CS, HIGH);
    delayMicroseconds(50); // Delay between SPI transactions
}

void setup() {
    // 1. Initialize Phase 1 Pins (SPI & default CLK)
    pinMode(SPI_CS, OUTPUT);
    pinMode(SPI_SCK, OUTPUT);
    pinMode(SPI_MOSI, OUTPUT);
    pinMode(CLK_PIN, OUTPUT);
    
    // Initial states
    digitalWrite(SPI_CS, HIGH);
    digitalWrite(SPI_SCK, LOW);
    digitalWrite(CLK_PIN, LOW); // Hold ADC clock low during setup
    delay(10); // Give FPGA time to wake up fully

    // 2. Execute Phase 1: SPI Configuration Sequence
    send_spi_command(0x0180); // Set Trigger Level to 128
    send_spi_command(0x0280); // Set Trigger Position to Pre-fill 50%
    send_spi_command(0x0001); // Set Run=1, Edge=Rising, Ch=1 (ARMED)

    // 3. Execute Phase 2: Start PIO ADC Emulator
    PIO pio = pio0;
    uint sm = 0;
    
    // Load program into PIO instruction memory
    uint offset = pio_add_program(pio, &adc_emu_program);
    pio_sm_config c = pio_get_default_sm_config();
    sm_config_set_wrap(&c, offset, offset + 1);

    // Configure Data Output Pins (GPIO 0-7)
    sm_config_set_out_pins(&c, DATA_PIN_BASE, 8);
    for (int i = 0; i < 8; i++) {
        pio_gpio_init(pio, DATA_PIN_BASE + i);
    }
    pio_sm_set_consecutive_pindirs(pio, sm, DATA_PIN_BASE, 8, true);

    // Configure Clock Output Pin as Side-set
    sm_config_set_sideset(&c, 1, false, false);
    sm_config_set_sideset_pins(&c, CLK_PIN);
    pio_gpio_init(pio, CLK_PIN);
    pio_sm_set_consecutive_pindirs(pio, sm, CLK_PIN, 1, true);

    // Calculate and set clock divider for 25 MHz Output
    // The PIO program takes 2 instructions per loop (one for LOW, one for HIGH).
    // To get a 25 MHz wave (40ns), the PIO must run at 50 MHz (20ns per instruction).
    float sys_freq = (float)clock_get_hz(clk_sys); // Usually 125,000,000 or 133,000,000
    float div = sys_freq / 2000000.0; // 125 / 50 = 2.5
    sm_config_set_clkdiv(&c, div);

    // Initialize and arm the PIO state machine
    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);

    delay(10); // Give FPGA time to wake up fully

    // 2. Execute Phase 1: SPI Configuration Sequence
    send_spi_command(0x0180); // Set Trigger Level to 128
    send_spi_command(0x0280); // Set Trigger Position to Pre-fill 50%
    send_spi_command(0x0001); // Set Run=1, Edge=Rising, Ch=1 (ARMED)
}

void loop() {
    // The PIO hardware is completely autonomous. 
    // The CPU is now 100% free for other tasks or debugging.
    delay(1000);
}