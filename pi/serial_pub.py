import serial, re, json, os, time
from datetime import datetime, timezone
import paho.mqtt.client as mqtt

SERIAL_PORT = '/dev/ttyACM0'
BAUD = 9600
TOPIC = "quietzone/area1/reading"
BROKER = "172.22.165.45"
PORT = 8883
BUFFER = os.path.expanduser("~/buffer.jsonl")

client = mqtt.Client()
client.tls_set(ca_certs="/etc/mosquitto/ca.crt")
client.tls_insecure_set(True)
client.username_pw_set("qzuser", "qzpass123")

online = False

def on_connect(client, userdata, flags, rc):
    global online
    online = (rc == 0)
    print("connected" if online else f"connect failed rc={rc}")

def on_disconnect(client, userdata, rc):
    global online
    online = False
    print("disconnected, buffering...")

client.on_connect = on_connect
client.on_disconnect = on_disconnect

try:
    client.connect(BROKER, PORT, 10)
    client.loop_start()
    time.sleep(1)
except Exception as e:
    print("initial connect failed:", e)

LED_MAP = {
    "GREEN (quiet)": 0,
    "AMBER (medium)": 1,
    "RED (loud)": 2,
}

def flush_buffer():
    if not os.path.exists(BUFFER):
        return
    with open(BUFFER, "r") as f:
        lines = f.readlines()
    sent = 0
    for line in lines:
        try:
            info = client.publish(TOPIC, line.strip())
            if info.rc != 0:
                break
            sent += 1
        except Exception:
            break
    if sent:
        with open(BUFFER, "w") as f:
            f.writelines(lines[sent:])
        print(f"flushed {sent} buffered messages")

def open_serial():
    while True:
        try:
            s = serial.Serial(SERIAL_PORT, BAUD, timeout=2)
            print("serial opened:", SERIAL_PORT)
            return s
        except Exception as e:
            print("serial open failed:", e)
            time.sleep(2)

ser = open_serial()
print("serial_pub started. Reading from", SERIAL_PORT)

while True:
    try:
        line = ser.readline().decode(errors='ignore').strip()
        if not line or line.startswith("PIR changed:"):
            continue
        m = re.search(
            r'DB:\s*([\d.]+)\s*\|\s*LED:\s*([^|]+?)\s*\|\s*PIR:\s*(MOTION!|no motion)',
            line
        )
        if not m:
            continue

        payload = json.dumps({
            "db":  float(m.group(1)),
            "pir": 1 if m.group(3) == "MOTION!" else 0,
            "led": LED_MAP.get(m.group(2).strip(), 0),
            "ts":  datetime.now(timezone.utc).isoformat()
        })

        if client.is_connected():
            try:
                info = client.publish(TOPIC, payload)
                if info.rc == 0:
                    print("published", payload)
                    flush_buffer()
                else:
                    raise Exception(f"rc={info.rc}")
            except Exception:
                with open(BUFFER, "a") as f:
                    f.write(payload + "\n")
                print("buffered", payload)
        else:
            with open(BUFFER, "a") as f:
                f.write(payload + "\n")
            print("buffered", payload)
    except serial.SerialException:
        print("serial lost, reopening...")
        try:
            ser.close()
        except Exception:
            pass
        ser = open_serial()
    except Exception as e:
        print("error:", e)
