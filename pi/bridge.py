#!/usr/bin/env python3
"""ShuusshZone serial -> MariaDB bridge.

Reads the Arduino's USB serial output, parses the 'DB:xx.x' field,
and inserts (UTC timestamp, dB) into MariaDB.

Usage:
    python3 bridge.py /dev/ttyACM0        # Linux
    python3 bridge.py COM3                 # Windows
"""
import re
import sys
import time
import serial
import pymysql

# ---- config ----
SERIAL_PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"
BAUD = 9600
DB_HOST = "localhost"
DB_USER = "qz"
DB_PASS = "qz12345"
DB_NAME = "shuusshzone"
# ----------------

DB_RE = re.compile(r"DB:\s*(-?\d+(?:\.\d+)?)")

con = pymysql.connect(host=DB_HOST, user=DB_USER, password=DB_PASS,
                      database=DB_NAME, autocommit=True)

def save(db):
    con.ping(reconnect=True)
    with con.cursor() as cur:
        cur.execute("INSERT INTO readings VALUES (UTC_TIMESTAMP(), %s)", (db,))
    print("saved", db)

def main():
    print(f"Reading {SERIAL_PORT} at {BAUD} baud...")
    ser = serial.Serial(SERIAL_PORT, BAUD, timeout=2)
    time.sleep(2)  # Uno resets on serial open
    try:
        while True:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if not line:
                continue
            m = DB_RE.search(line)
            if m:
                try:
                    save(float(m.group(1)))
                except Exception as e:
                    print("db insert error:", e)
            else:
                print("ignored:", line)
    except KeyboardInterrupt:
        print("\nstopped")
    finally:
        ser.close()

if __name__ == "__main__":
    main()
