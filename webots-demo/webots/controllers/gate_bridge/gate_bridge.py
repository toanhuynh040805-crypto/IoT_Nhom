"""Webots measures ranges; ESP32 is the only counter. Run at real-time speed."""
from controller import Supervisor
import os, secrets, time, collections
import paho.mqtt.client as mqtt

ROOT = "nhom17/webots/"
robot = Supervisor()
step = int(robot.getBasicTimeStep())
person = robot.getFromDef("PERSON").getField("translation")
a, b = robot.getDevice("A"), robot.getDevice("B")
a.enable(step); b.enable(step)
keyboard = robot.getKeyboard(); keyboard.enable(step)
session = secrets.randbelow(2**31-1)+1
client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"pg-webots-bridge-{session}")
client.connect_async(os.getenv("PG_MQTT_HOST", "127.0.0.1"), 1883, 10)
client.loop_start()
seq=0
queue=collections.deque()
x=-2.0
active=None
pause=0.0
last_send=0.0
last_key=-1
was_connected=False
robot.setLabel(0, "PEOPLE GATE | 1 IN  2 OUT  3 FOUR IN  4 NORMAL  5 TURN  X STOP", .02, .02, .055, 0xFFFFFF, 0, "Arial")
print("Webots bridge: click 3D view and press 1/2/3/4/5; use real-time mode.")
def enqueue(key):
    if key==ord("1"): queue.extend(["IN"])
    elif key==ord("2"): queue.extend(["OUT"])
    elif key==ord("3"): queue.extend(["IN"]*4)
    elif key==ord("4"): queue.extend(["IN"]*4+["OUT"]*2)
    elif key==ord("5"): queue.extend(["TURN"])
try:
    while robot.step(step)!=-1:
        key=keyboard.getKey()
        if key!=-1 and key!=last_key:
            if key==ord("X"):
                queue.clear(); active=None; x=-2; pause=1.0
                session=secrets.randbelow(2**31-1)+1; seq=0
                last_send=time.monotonic()
            elif not active and not queue: enqueue(key)
        last_key=key
        dt=step/1000
        connected=client.is_connected()
        if connected and not was_connected:
            session=secrets.randbelow(2**31-1)+1; seq=0
            last_send=time.monotonic()
        was_connected=connected
        if not connected:
            # Do not move while disconnected; abandon an interrupted passage.
            queue.clear(); active=None; x=-2; pause=1.0
        elif pause>0: pause-=dt
        elif active is None and queue:
            active=queue.popleft(); x=2 if active=="OUT" else -2
        elif active:
            speed=.35*dt
            if active=="IN": x+=speed
            elif active=="OUT": x-=speed
            elif active=="TURN":
                x+=speed
                if x>=-.12: active="RETURN"
            elif active=="RETURN": x-=speed
            if (active=="IN" and x>=2) or (active in ("OUT","RETURN") and x<=-2):
                active=None; pause=.9
        person.setSFVec3f([x,-.22,0])
        now=time.monotonic()
        if client.is_connected() and now-last_send>=.10:
            seq+=1; last_send=now
            client.publish(ROOT+"distance", f"{session} {seq} {a.getValue():.2f} {b.getValue():.2f}", qos=0, retain=False)
        robot.setLabel(1, f"A {a.getValue():.1f} cm | B {b.getValue():.1f} cm | MQTT {'ONLINE' if client.is_connected() else 'OFFLINE'} | {active or 'IDLE'}", .02,.09,.045,0xFFFFFF,0,"Arial")
finally:
    client.disconnect();client.loop_stop()
