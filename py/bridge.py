import serial
import time
import csv

ARDUINO_PORT = '/dev/tty.usbmodem64E83369A8C02'  

arduino = serial.Serial(ARDUINO_PORT, 9600, timeout=1)
print(f"Connected to Arduino: {ARDUINO_PORT}")
time.sleep(2)


rows = []
with open('ambient_history-10_2.csv') as f:
    for line in f:
        line = line.strip()
        if not line or line.startswith(',') or line.startswith('timestamp'):
            continue
        parts = line.split(',')
        if len(parts) == 10:
            try:
                rows.append({
                    'co2':  float(parts[9]),
                    'voc':  float(parts[7]),
                    'pm25': float(parts[2])
                })
            except:
                pass

print(f"Loaded {len(rows)} readings")
print("Playing through session data...\n")

index = 0
while True:
    row = rows[index % len(rows)]

    co2  = row['co2']
    voc  = row['voc']
    pm25 = row['pm25']

    msg = f"{co2:.1f},{voc:.1f},{pm25:.1f}\n"
    arduino.write(msg.encode())

    print(f"[{index+1}/{len(rows)}] CO2: {co2:.0f} | VOC: {voc:.0f} | PM2.5: {pm25:.1f}")

    index += 1

    time.sleep(3)