"""Record a gesture from the NUCLEO and generate replay_data.h for the firmware.

Prerequisites:
  1. In Core/Inc/config.h set RECORDING 1, then build and flash.
  2. pip install pyserial
  3. Find the port: ls /dev/tty.usb*   (on Mac)
Usage:
  python record_gesture.py /dev/tty.usbmodemXXXX --out-dir ../Core/Inc
The raw samples CSV is written next to this script (tools/gesture.csv),
so only replay_data.h goes into Core/Inc.
Then set RECORDING 0 and REPLAY 1 in config.h for replay.
"""
import argparse
import csv
import os
import sys
import time

import serial

N_SAMPLES = 480  # 4 s at 120 Hz
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("port", help="serial port of the NUCLEO")
    parser.add_argument("--out-dir", default=".", help="folder for replay_data.h")
    parser.add_argument("--csv-dir", default=SCRIPT_DIR, help="folder for gesture.csv (default: tools/)")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--samples", type=int, default=N_SAMPLES)
    args = parser.parse_args()

    rows = []
    bad_lines = 0
    with serial.Serial(args.port, args.baud, timeout=1) as ser:
        ser.reset_input_buffer()
        print("Perform the gesture now...")
        t_start = time.time()
        while len(rows) < args.samples:
            raw = ser.readline().decode(errors="ignore").strip()
            if not raw.startswith("D,"):
                continue
            try:
                _, x, y, z = raw.split(",")
                rows.append((int(x), int(y), int(z)))
            except ValueError:
                bad_lines += 1  # line truncated by the UART
        elapsed = time.time() - t_start

    print(f"Samples collected: {len(rows)} in {elapsed:.2f} s (discarded lines: {bad_lines})")
    if elapsed > 0:
        print(f"Average rate: {len(rows) / elapsed:.1f} Hz")

    os.makedirs(args.csv_dir, exist_ok=True)
    csv_path = os.path.join(args.csv_dir, "gesture.csv")
    with open(csv_path, "w", newline="") as f:
        csv.writer(f).writerows(rows)

    os.makedirs(args.out_dir, exist_ok=True)
    h_path = os.path.join(args.out_dir, "replay_data.h")
    with open(h_path, "w") as f:
        f.write("#ifndef REPLAY_DATA_H\n#define REPLAY_DATA_H\n")
        f.write("#include <stdint.h>\n")
        f.write(f"#define REPLAY_LEN {len(rows)}\n")
        f.write("static const int16_t replay_mg[REPLAY_LEN][3] = {\n")
        for x, y, z in rows:
            f.write(f"  {{{x}, {y}, {z}}},\n")
        f.write("};\n#endif\n")

    print(f"Written {csv_path} and {h_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
