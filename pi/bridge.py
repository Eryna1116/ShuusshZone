import json, time, pymysql
from datetime import datetime, timezone
import paho.mqtt.client as mqtt

BROKER = "172.22.165.45"
PORT = 8883
TOPIC = "quietzone/area1/reading"
ALERT_TOPIC = "quietzone/area1/alert"

ON_DB = 48.0
OFF_DB = 42.0
HOLD_SEC = 10

con = pymysql.connect(host="localhost", user="qz", password="qz12345",
                      database="quietzone", autocommit=True)

alerting = False
since = None

def on_message(client, userdata, msg):
    global alerting, since
    try:
        data = json.loads(msg.payload)
        db  = float(data["db"])
        pir = int(data.get("pir", 0))
        led = int(data.get("led", 0))
        ts  = datetime.fromisoformat(data.get("ts", datetime.now(timezone.utc).isoformat()))

        con.ping(reconnect=True)
        with con.cursor() as cur:
            cur.execute(
                "INSERT INTO readings (ts, db, pir, led) VALUES (%s, %s, %s, %s)",
                (ts, db, pir, led)
            )

        now = time.time()
        if not alerting:
            if db > ON_DB:
                if since is None:
                    since = now
                if now - since >= HOLD_SEC:
                    alerting = True
                    since = None
                    with con.cursor() as cur:
                        cur.execute(
                            "INSERT INTO alerts (ts, state, db) VALUES (%s, %s, %s)",
                            (ts, "ALERT", db)
                        )
                    client.publish(ALERT_TOPIC, "ALERT")
                    print("ALERT triggered")
            else:
                since = None
        else:
            if db < OFF_DB:
                alerting = False
                with con.cursor() as cur:
                    cur.execute(
                        "INSERT INTO alerts (ts, state, db) VALUES (%s, %s, %s)",
                        (ts, "CLEAR", db)
                    )
                client.publish(ALERT_TOPIC, "CLEAR")
                print("ALERT cleared")
    except Exception as e:
        print("error:", e)

client = mqtt.Client()
client.tls_set(ca_certs="/etc/mosquitto/ca.crt")
client.tls_insecure_set(True)
client.username_pw_set("qzuser", "qzpass123")
client.on_message = on_message
client.connect(BROKER, PORT, 60)
client.subscribe(TOPIC)
print("bridge started, waiting for messages...")
client.loop_forever()
