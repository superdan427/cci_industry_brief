import serial

# CHANGE THIS TO YOUR ARDUINO PORT
PORT = '/dev/tty.usbmodem64E83369A8C02'
BAUD = 9600

ser = serial.Serial(PORT, BAUD, timeout=1)

print(f"Connected to {PORT}\n")

while True:
    try:
        line = ser.readline().decode('utf-8').strip()

        if not line:
            continue

        # Only print CO2 lines
        if "CO2:" in line:
            print(line)

    except KeyboardInterrupt:
        print("\nDisconnected")
        ser.close()
        break