"""Usage: python record.py COM3 squat [seconds]   (pip install pyserial)
The board sends lines "D,x,y,z" in thousandths of g."""
import sys, time, pathlib
import serial

port, label = sys.argv[1], sys.argv[2]
seconds = int(sys.argv[3]) if len(sys.argv) > 3 else 30
FS = 120

folder = pathlib.Path("data"); folder.mkdir(exist_ok=True)
n = 1
while (folder / f"{label}_{n:02d}.csv").exists():
    n += 1
path = folder / f"{label}_{n:02d}.csv"

with serial.Serial(port, 115200, timeout=1) as ser:
    for i in (3, 2, 1):
        print(f"Start {label} in {i}..."); time.sleep(1)
    ser.reset_input_buffer()
    ser.readline()                       # discard the partial line
    rows, start = [], time.time()
    while len(rows) < seconds * FS and time.time() - start < seconds + 5:
        parts = ser.readline().decode(errors="ignore").strip().split(",")
        if len(parts) != 4 or parts[0] != "D":
            continue
        try:
            rows.append([int(v) / 1000 for v in parts[1:]])
        except ValueError:
            continue

path.write_text("x,y,z\n" + "".join(f"{x},{y},{z}\n" for x, y, z in rows))
rate = len(rows) / (time.time() - start)
print(f"Saved {path}: {len(rows)} samples, {rate:.0f} Hz")
