import serial
import time
import sys
import matplotlib.pyplot as plt

# ======================= CONFIGURATION =======================
PORT = "COM5"  # Change to your actual Pico COM port
BAUD = 115200
SAMPLES = 1024

def send_command(ser, cmd):
    """Sends a text command to the Pico and waits for an acknowledgment."""
    full_cmd = f"{cmd}\n"
    ser.write(full_cmd.encode('utf-8'))
    time.sleep(0.05)  # Short delay to give the Pico time to parse
    
    response = ""
    while ser.in_waiting:
        response += ser.readline().decode('utf-8', errors='ignore')
    
    print(f"[RX]: {response.strip()}")
    return response

def init_system(ser):
    """Initializes the analog frontend, calibration DACs, and FPGA configurations."""
    print("\n--- STARTING SYSTEM INITIALIZATION ---")
    
    commands = [
        "FE:DAC:SET A,4096", "FE:DAC:SET B,0", "FE:DAC:SET C,2048", "FE:DAC:SET D,2048",
        "FE:CH1:ACDC 0", "FE:CH1:ATTEN 0", "FE:CH2:ACDC 0", "FE:CH2:ATTEN 0",
        "FE:ADC:S1 0", "FE:ADC:S2 0",
        "FPGA:TRIGLEVEL 128", "FPGA:PRETRIG 128", "FPGA:DECIMATION 0",
        "FPGA:EDGE RISING", "FPGA:SOURCE CHAN1"
    ]
    
    for cmd in commands:
        print(f"[TX]: {cmd}")
        send_command(ser, cmd)
        
    print("--- SYSTEM INITIALIZATION COMPLETE ---\n")

def capture_waveform(ser):
    """Triggers an FPGA capture and reads the raw 1024-byte parallel data block."""
    ser.write(b"FPGA:CAPTURE\n")
    
    raw_data = ser.read(SAMPLES)
    if len(raw_data) < SAMPLES:
        print(f"Error: Incomplete transfer. Got {len(raw_data)} bytes.")
        return None
        
    return list(raw_data)

def live_plot_mode(ser):
    """Handles the continuous live plotting loop."""
    print("\n[+] Entering Live Plot Mode. Press Ctrl+C in terminal to stop and return to prompt.")
    
    plt.ion()
    fig, ax = plt.subplots()
    line, = ax.plot(range(SAMPLES), [0]*SAMPLES, color='cyan')
    ax.set_ylim(-5, 260)
    ax.set_title("Real-Time Hardware Frontend Capture")
    ax.grid(True, color='gray', linestyle='--', alpha=0.5)
    fig.patch.set_facecolor('#121212')
    ax.set_facecolor('#1e1e1e')
    ax.xaxis.label.set_color('white')
    ax.yaxis.label.set_color('white')
    ax.title.set_color('white')
    ax.tick_params(colors='white')
    
    try:
        while True:
            data = capture_waveform(ser)
            if data:
                line.set_ydata(data)
                fig.canvas.draw()
                fig.canvas.flush_events()
            time.sleep(0.05)
    except KeyboardInterrupt:
        print("\n[-] Exiting Live Plot Mode...")
    finally:
        plt.close(fig)
        plt.ioff()

# ======================= MAIN EXECUTION =======================
if __name__ == "__main__":
    ser = None
    try:
        ser = serial.Serial(PORT, BAUD, timeout=3)
        time.sleep(2)  # Wait for bootloader
        ser.reset_input_buffer()
        
        init_system(ser)
        
        print("Type any hardware command (e.g. 'FE:DAC:SET A,1000').")
        print("Type 'PLOT' to enter live view.")
        print("Type 'QUIT' or 'EXIT' to close the script.\n")
        
        while True:
            try:
                cmd = input("SYS> ").strip()
            except KeyboardInterrupt:
                break
                
            if not cmd:
                continue
                
            cmd_upper = cmd.upper()
            
            if cmd_upper in ['QUIT', 'EXIT']:
                break
            elif cmd_upper == 'PLOT':
                live_plot_mode(ser)
            else:
                send_command(ser, cmd_upper)
                
    except serial.SerialException as e:
        print(f"Serial Error: {e}")
    finally:
        print("\nClosing serial connection.")
        if ser and ser.is_open:
            ser.close()
        sys.exit(0)