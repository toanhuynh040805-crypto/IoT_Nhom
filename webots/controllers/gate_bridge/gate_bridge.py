"""Webots measures ranges; ESP32 is the only counter. Run at real-time speed."""
from controller import Supervisor
import os, secrets, time, collections, math, json
import paho.mqtt.client as mqtt

ROOT = "nhom17/webots/"
robot = Supervisor()
step = int(robot.getBasicTimeStep())
person = robot.getFromDef("PERSON").getField("translation")
a, b = robot.getDevice("A"), robot.getDevice("B")
visual_rotation = robot.getFromDef("VISITOR_VISUAL").getField("rotation")
limbs = {name: robot.getFromDef(name).getField("rotation") for name in ("ARM_L","ARM_R","LEG_L","LEG_R")}
lamp = robot.getFromDef("STATUS_LAMP")
lamp_color = lamp.getField("baseColor")
lamp_glow = lamp.getField("emissiveColor")
WALK_SPEED = 0.55
SAMPLE_INTERVAL = 0.05
gait = 0.0
facing = 0.0
latest_status = (0.0, {})
def on_connect(c, userdata, flags, reason_code, properties):
    if not reason_code.is_failure:
        c.subscribe(ROOT + "status", qos=0)
def on_message(c, userdata, msg):
    global latest_status
    try:
        p = json.loads(msg.payload)
        if all(type(p.get(k)) is int for k in ("in","out","current","max")) and p["current"] == p["in"] - p["out"] and p["max"] > 0:
            latest_status = (time.monotonic(), p)
    except (ValueError, TypeError, AttributeError):
        pass
a.enable(step); b.enable(step)
keyboard = robot.getKeyboard(); keyboard.enable(step)
session = secrets.randbelow(2**31-1)+1
client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"pg-webots-bridge-{session}")
client.on_connect = on_connect
client.on_message = on_message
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
robot.setLabel(0, "PEOPLE GATE  /  CAFE ENTRY LAB", .02, .018, .057, 0x19324D, 0, "Arial")
robot.setLabel(2, "1 IN  |  2 OUT  |  3 FOUR IN  |  4 NORMAL  |  5 TURN  |  X STOP", .02, .91, .038, 0x19324D, 0, "Arial")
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
            facing=math.pi if active=="OUT" else 0.0
        elif active:
            speed=WALK_SPEED*dt
            if active=="IN": x+=speed
            elif active=="OUT": x-=speed
            elif active=="TURN":
                x+=speed
                if x>=-.12: active="RETURN"; facing=math.pi
            elif active=="RETURN": x-=speed
            if (active=="IN" and x>=2) or (active in ("OUT","RETURN") and x<=-2):
                active=None; pause=.9
        person.setSFVec3f([x,-.22,0])
        visual_rotation.setSFRotation([0,0,1,facing])
        gait += dt * 2 * math.pi * 1.7
        swing = 0.33 * math.sin(gait) if active else 0.0
        for name, sign in (("ARM_L",-1),("ARM_R",1),("LEG_L",1),("LEG_R",-1)):
            limbs[name].setSFRotation([0,1,0,sign*swing])
        now=time.monotonic()
        if client.is_connected() and now-last_send>=SAMPLE_INTERVAL:
            seq+=1; last_send=now
            client.publish(ROOT+"distance", f"{session} {seq} {a.getValue():.2f} {b.getValue():.2f}", qos=0, retain=False)
        robot.setLabel(1, f"A {a.getValue():.1f} cm   B {b.getValue():.1f} cm   |   A-B 40 cm   |   MQTT {'ONLINE' if connected else 'OFFLINE'}   |   {active or 'IDLE'}", .02,.079,.040,0x19324D,0,"Arial")
        received, status = latest_status
        live = connected and now-received < 2.5 and status.get("source") == "WEBOTS" and status.get("fresh") is True
        if live:
            over = status["current"] > status["max"]
            at_max = status["current"] == status["max"]
            color = [0.95,0.08,0.10] if over else [0.95,0.55,0.08] if at_max else [0.08,0.82,0.37]
            robot.setLabel(3, f"ESP32   IN {status['in']}   OUT {status['out']}   CURRENT {status['current']}/{status['max']}", .02,.14,.046,0xB91C1C if over else 0x19324D,0,"Arial")
        else:
            color = [0.29,0.33,0.36]
            robot.setLabel(3, "ESP32  |  WAITING FOR LIVE WEBOTS STATUS", .02,.14,.046,0x19324D,0,"Arial")
        lamp_color.setSFColor(color)
        lamp_glow.setSFColor([v*.55 for v in color])
finally:
    client.disconnect();client.loop_stop()
