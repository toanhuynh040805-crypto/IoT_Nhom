"""Local demo bridge + durable MQTT reporting. Never computes people counts."""
import csv
import io
import json
import math
import os
import sqlite3
import threading
import time
import uuid
from datetime import date
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlparse, parse_qs

ROOT = Path(__file__).resolve().parent
DB = Path(os.environ.get("IOT_DB", str(ROOT / "data" / "people.sqlite3")))
PREFIX = "nhom17/people/"
HOST = os.environ.get("MQTT_HOST", "127.0.0.1")
PORT = int(os.environ.get("MQTT_PORT", "1883"))
SERIAL_URL = os.environ.get("WOKWI_SERIAL", "rfc2217://127.0.0.1:4000")
HTTP_PORT = int(os.environ.get("IOT_HTTP_PORT", "8090"))
mqtt_client = None
broker_online = False
last_live = 0.0
serial_link = None
serial_lock = threading.Lock()
last_ack = 0.0

def db():
    c = sqlite3.connect(DB, timeout=10)
    c.row_factory = sqlite3.Row
    return c

def init_db():
    DB.parent.mkdir(parents=True, exist_ok=True)
    with db() as c:
        c.executescript("""
        PRAGMA journal_mode=WAL;
        CREATE TABLE IF NOT EXISTS snapshots(id INTEGER PRIMARY KEY, ts REAL NOT NULL,
          incoming INTEGER NOT NULL, outgoing INTEGER NOT NULL, current INTEGER NOT NULL,
          capacity INTEGER NOT NULL, status TEXT NOT NULL, retained INTEGER NOT NULL);
        CREATE TABLE IF NOT EXISTS events(id INTEGER PRIMARY KEY, ts REAL NOT NULL,
          event TEXT NOT NULL, incoming INTEGER NOT NULL, outgoing INTEGER NOT NULL,
          current INTEGER NOT NULL, consistent INTEGER NOT NULL);
        CREATE TABLE IF NOT EXISTS alerts(id INTEGER PRIMARY KEY, started REAL NOT NULL,
          ended REAL, peak INTEGER NOT NULL, capacity INTEGER NOT NULL, acknowledged REAL);
        CREATE TABLE IF NOT EXISTS commands(id INTEGER PRIMARY KEY, ts REAL NOT NULL,
          action TEXT NOT NULL, value TEXT NOT NULL, outcome TEXT NOT NULL);
        CREATE INDEX IF NOT EXISTS ix_snap_ts ON snapshots(ts);
        CREATE INDEX IF NOT EXISTS ix_event_ts ON events(ts);
        """)

def integer(p, key, minimum=0, maximum=2147483647):
    v = p.get(key)
    if type(v) is not int or not minimum <= v <= maximum:
        raise ValueError("Invalid " + key)
    return v

def record(topic, p, retained=False, now=None):
    """Persist only valid MQTT payloads; status remains authoritative."""
    global last_live
    if not isinstance(p, dict):
        raise ValueError("Expected JSON object")
    now = time.time() if now is None else now
    if topic not in (PREFIX + "status", PREFIX + "event"):
        return
    a, b, cur = (integer(p, k) for k in ("in", "out", "current"))
    with db() as c:
        if topic == PREFIX + "status":
            cap = integer(p, "max", 1, 999)
            status = p.get("status")
            if status not in ("AVAILABLE", "MAX", "OVER_LIMIT"):
                raise ValueError("Unknown status")
            if a-b != cur or status != ("OVER_LIMIT" if cur > cap else "MAX" if cur == cap else "AVAILABLE"):
                raise ValueError("Inconsistent status")
            c.execute("INSERT INTO snapshots(ts,incoming,outgoing,current,capacity,status,retained) VALUES(?,?,?,?,?,?,?)",
                      (now,a,b,cur,cap,status,int(retained)))
            if not retained:
                open_alert = c.execute("SELECT id FROM alerts WHERE ended IS NULL ORDER BY id DESC LIMIT 1").fetchone()
                if status == "OVER_LIMIT":
                    if open_alert:
                        c.execute("UPDATE alerts SET peak=max(peak,?) WHERE id=?", (cur,open_alert["id"]))
                    else:
                        c.execute("INSERT INTO alerts(started,peak,capacity) VALUES(?,?,?)", (now,cur,cap))
                elif open_alert:
                    c.execute("UPDATE alerts SET ended=? WHERE id=?", (now,open_alert["id"]))
                last_live = now
        else:
            if retained:
                return
            event = p.get("event")
            if event not in ("IN","OUT","RESET","SET_MAX"):
                raise ValueError("Unknown event")
            c.execute("INSERT INTO events(ts,event,incoming,outgoing,current,consistent) VALUES(?,?,?,?,?,?)",
                      (now,event,a,b,cur,int(a-b==cur)))

def state():
    with db() as c:
        row = c.execute("SELECT * FROM snapshots ORDER BY id DESC LIMIT 1").fetchone()
        recent = c.execute("SELECT * FROM events ORDER BY id DESC LIMIT 50").fetchall()
        alerts = c.execute("SELECT * FROM alerts ORDER BY id DESC LIMIT 30").fetchall()
        commands = c.execute("SELECT * FROM commands ORDER BY id DESC LIMIT 20").fetchall()
    return dict(snapshot=dict(row) if row else None,
                mqtt=broker_online, live=bool(broker_online and time.time()-last_live<15),
                serial_recent=bool(time.time()-last_ack<15),
                events=[dict(x) for x in recent], alerts=[dict(x) for x in alerts],
                commands=[dict(x) for x in commands])

def report(day):
    date.fromisoformat(day)
    with db() as c:
        hours = c.execute("""SELECT strftime('%H',ts,'unixepoch','localtime') AS hour,
             sum(event='IN') AS incoming, sum(event='OUT') AS outgoing
             FROM events WHERE date(ts,'unixepoch','localtime')=? GROUP BY hour ORDER BY hour""",(day,)).fetchall()
        peak = c.execute("""SELECT max(current) AS peak,count(*) AS samples FROM snapshots
             WHERE retained=0 AND date(ts,'unixepoch','localtime')=?""",(day,)).fetchone()
        records = c.execute("""SELECT * FROM events WHERE date(ts,'unixepoch','localtime')=?
             ORDER BY id""",(day,)).fetchall()
    by_hour = {int(r["hour"]):dict(r) for r in hours}
    return dict(day=day, hours=[by_hour.get(h,dict(hour=f"{h:02}",incoming=0,outgoing=0)) for h in range(24)],
                peak=peak["peak"], samples=peak["samples"], events=[dict(r) for r in records])

def frame(a=None,b=None,real=False):
    """Wait for matching firmware ACK AFTER the original loop has run."""
    global serial_link,last_ack
    if not real:
        integer({"a":a},"a",2,400); integer({"b":b},"b",2,400)
    if not serial_lock.acquire(timeout=2):
        raise RuntimeError("Bridge busy")
    try:
        import serial
        if serial_link is None or not serial_link.is_open:
            serial_link = serial.serial_for_url(SERIAL_URL,baudrate=115200,timeout=0.25,write_timeout=3)
        ident = uuid.uuid4().hex
        line = f"REAL {ident}\n" if real else f"SIM {ident} {a} {b}\n"
        serial_link.write(line.encode("ascii"))
        deadline=time.monotonic()+12
        target=("SIM_ACK "+ident).encode()
        buffered=b""
        while time.monotonic()<deadline:
            chunk=serial_link.readline()
            if not chunk: continue
            buffered+=chunk
            if not buffered.endswith(b"\n"):
                if len(buffered)>8192: buffered=b""
                continue
            raw=buffered.strip(); buffered=b""
            if raw==target:
                last_ack=time.time()
                return dict(ack=True,a=a,b=b,mode="real" if real else "virtual")
        raise RuntimeError("No firmware ACK; keep Wokwi tab visible and build demo firmware")
    except Exception:
        if serial_link is not None:
            try: serial_link.close()
            except Exception: pass
        serial_link=None
        raise
    finally:
        serial_lock.release()

def command(action,value):
    if action=="reset":
        payload="RESET"
    elif action=="max":
        payload=str(integer({"v":value},"v",1,999))
    else:
        raise ValueError("Unknown command")
    if not broker_online or mqtt_client is None:
        raise RuntimeError("MQTT disconnected")
    result=mqtt_client.publish(PREFIX+"cmd/"+action,payload,qos=1,retain=False)
    if result.rc != 0:
        raise RuntimeError("MQTT publish rejected")
    result.wait_for_publish(timeout=3)
    if not result.is_published():
        raise RuntimeError("No broker acknowledgement")
    with db() as c:
        c.execute("INSERT INTO commands(ts,action,value,outcome) VALUES(?,?,?,?)",
                  (time.time(),action,payload,"BROKER_ACK_ONLY"))
    return {"sent":True,"note":"Broker acknowledged; verify ESP32 status/event separately"}

def start_mqtt():
    global mqtt_client
    import paho.mqtt.client as mqtt
    def connected(client, userdata, flags, reason, props):
        global broker_online,last_live
        broker_online=not reason.is_failure
        last_live=0
        if broker_online: client.subscribe([(PREFIX+"status",1),(PREFIX+"event",1)])
    def disconnected(client,userdata,flags,reason,props):
        global broker_online,last_live
        broker_online=False; last_live=0
    def received(client,userdata,msg):
        try:
            record(msg.topic,json.loads(msg.payload.decode("utf-8")),msg.retain)
        except (ValueError,UnicodeError,sqlite3.Error) as exc:
            print("Rejected MQTT message:",exc,flush=True)
    mqtt_client=mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,client_id="nhom17-admin-"+uuid.uuid4().hex[:8])
    mqtt_client.on_connect=connected
    mqtt_client.on_disconnect=disconnected
    mqtt_client.on_message=received
    mqtt_client.reconnect_delay_set(1,10)
    mqtt_client.connect_async(HOST,PORT,30)
    mqtt_client.loop_start()

class Handler(BaseHTTPRequestHandler):
    def send_data(self,status,data,typ="application/json; charset=utf-8",extra=None):
        if not isinstance(data,bytes): data=json.dumps(data,ensure_ascii=False,allow_nan=False).encode()
        self.send_response(status)
        self.send_header("Content-Type",typ)
        self.send_header("Content-Length",str(len(data)))
        self.send_header("Cache-Control","no-store")
        self.send_header("X-Content-Type-Options","nosniff")
        for k,v in (extra or {}).items(): self.send_header(k,v)
        self.end_headers(); self.wfile.write(data)
    def safe_host(self):
        return self.headers.get("Host","") in (f"127.0.0.1:{HTTP_PORT}",f"localhost:{HTTP_PORT}")
    def do_GET(self):
        if not self.safe_host(): return self.send_data(403,{"error":"Local host only"})
        u=urlparse(self.path)
        try:
            if u.path=="/api/state": return self.send_data(200,state())
            if u.path in ("/api/report","/api/export.csv"):
                day=parse_qs(u.query).get("day",[date.today().isoformat()])[0]
                r=report(day)
                if u.path=="/api/report": return self.send_data(200,r)
                out=io.StringIO()
                w=csv.writer(out)
                w.writerow(["timestamp_local","event","in","out","current_raw","consistent"])
                for e in r["events"]:
                    w.writerow([time.strftime("%Y-%m-%d %H:%M:%S",time.localtime(e["ts"])),e["event"],e["incoming"],e["outgoing"],e["current"],e["consistent"]])
                return self.send_data(200,("\ufeff"+out.getvalue()).encode(),"text/csv; charset=utf-8",{"Content-Disposition":f'attachment; filename="people-{day}.csv"'})
            assets={"/":("index.html","text/html"),"/app.js":("app.js","text/javascript"),"/scene.js":("scene.js","text/javascript"),"/styles.css":("styles.css","text/css")}
            if u.path in assets:
                name,typ=assets[u.path]
                return self.send_data(200,(ROOT/"web"/name).read_bytes(),typ+"; charset=utf-8")
            self.send_data(404,{"error":"Not found"})
        except (ValueError,sqlite3.Error,OSError) as e: self.send_data(400,{"error":str(e)})
    def do_POST(self):
        origin=self.headers.get("Origin")
        if not self.safe_host() or (origin and origin not in (f"http://127.0.0.1:{HTTP_PORT}",f"http://localhost:{HTTP_PORT}")):
            return self.send_data(403,{"error":"Local same-origin only"})
        try:
            n=int(self.headers.get("Content-Length","0"))
            if not 0<n<=4096 or self.headers.get_content_type()!="application/json":
                raise ValueError("JSON body required")
            p=json.loads(self.rfile.read(n))
            if not isinstance(p,dict): raise ValueError("JSON object required")
            if self.path=="/api/frame": result=frame(p.get("a"),p.get("b"),p.get("real") is True)
            elif self.path=="/api/command": result=command(p.get("action"),p.get("value"))
            elif self.path=="/api/alert/ack":
                ident=integer(p,"id",1)
                with db() as c:
                    changed=c.execute("UPDATE alerts SET acknowledged=? WHERE id=? AND acknowledged IS NULL",(time.time(),ident)).rowcount
                result={"acknowledged":bool(changed)}
            else: return self.send_data(404,{"error":"Not found"})
            self.send_data(200,result)
        except ValueError as e: self.send_data(400,{"error":str(e)})
        except Exception as e: self.send_data(503,{"error":str(e)})

if __name__=="__main__":
    init_db()
    start_mqtt()
    print(f"Simulator & Admin: http://127.0.0.1:{HTTP_PORT}",flush=True)
    ThreadingHTTPServer(("127.0.0.1",HTTP_PORT),Handler).serve_forever()
