from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from collections import deque
import json
import time

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data"

import os
import urllib.request
import urllib.error
import urllib.parse
import re
import math
import threading

config_path = DATA / "wisdom-medicamento.json"
thermal_history = DATA / "wisdom-temperatura.jsonl"
lock = threading.Lock()
samples = deque()
try:
    config = json.loads(config_path.read_text(encoding="utf8"))
except FileNotFoundError:
    config = {"name": "", "limit": None}
thermal = {"mean": None, "high": False, "count": 0}

history_path = DATA / "wisdom-acoes.jsonl"

def persist(new):
    temp = config_path.with_suffix(".tmp")
    temp.write_text(json.dumps(new), encoding="utf8")
    temp.replace(config_path)
    config.update(new)

def update_inventory():
    if config.get("quantity") is None or not history_path.exists():
        return
    with history_path.open("rb") as rows:
        rows.seek(config["offset"])
        ids = set(config.get("counted", []))
        quantity = config["quantity"]
        offset = rows.tell()
        for line in rows:
            if not line.endswith(b"\n"):
                break
            event = json.loads(line)
            if event.get("type") == "patient_confirmed" and event.get("id") and event["id"] not in ids:
                quantity = max(0, quantity-1)
                ids.add(event["id"])
            offset = rows.tell()
        if offset != config["offset"]:
            persist(dict(config, quantity=quantity, offset=offset, counted=list(ids)))

def follow_temperature():
    last_seen = 0
    while True:
        time.sleep(1)
        now = time.time()
        try:
            path = DATA / "wisdom-estado.json"
            seen = path.stat().st_mtime
            reading = json.loads(path.read_text(encoding="utf8")).get("temperatureC")
        except (OSError, ValueError):
            continue
        with lock:
            update_inventory()
            while samples and samples[0][0] <= now - 60:
                samples.popleft()
            if seen != last_seen and now-seen < 15 and isinstance(reading,(float,int)) and math.isfinite(reading):
                samples.append((seen,reading))
                last_seen = seen
            mean = sum(v for _,v in samples)/len(samples) if samples and now-seen<15 else None
            limit = config["limit"]
            high = mean is not None and limit is not None and mean > limit
            if high and not thermal["high"]:
                entry = dict(type="thermal_alert",at=round(now*1000),label=config["name"],mean=round(mean,2),limit=limit)
                with thermal_history.open("a",encoding="utf8") as out:
                    print(json.dumps(entry),file=out)
            thermal.update(mean=mean,high=high,count=len(samples))

DIRECT=os.environ.get("CURUPIRA_TRANSPORT")=="firebase"
if not DIRECT:threading.Thread(target=follow_temperature,daemon=True).start()

cloud_view = None
cloud_message = "Dados locais · Firebase aguardando conexão"
cloud_base = "https://curupiracare-default-rtdb.firebaseio.com/alertas/curupira_med/box_01/painel.json"

from datetime import datetime, timezone, timedelta

def daily_outcomes():
    cycles = {}
    if history_path.exists():
        with history_path.open(encoding="utf8") as rows:
            for line in rows:
                try:
                    e = json.loads(line)
                    kind = e.get("type")
                    if not e.get("occurrenceId") or kind not in ("box_open","late","patient_confirmed"):
                        continue
                    stamp = e.get("at") or datetime.fromisoformat(e["receivedAt"]).timestamp()*1000
                    group = cycles.setdefault(e["occurrenceId"], {})
                    group[kind] = min(stamp,group.get(kind,stamp))
                except (ValueError,TypeError,KeyError):
                    continue
    totals = {}
    brasilia = timezone(timedelta(hours=-3))
    now = time.time()*1000
    for cycle in cycles.values():
        opened = cycle.get("box_open")
        if not opened:
            continue
        day = datetime.fromtimestamp(opened/1000,brasilia).date().isoformat()
        counts = totals.setdefault(day,dict(onTime=0,delayed=0,unconfirmed=0))
        confirmed = cycle.get("patient_confirmed")
        if confirmed is not None:
            expired = cycle.get("late",float("inf")) <= confirmed or confirmed-opened > 20000
            counts["delayed" if expired else "onTime"] += 1
        elif "late" in cycle or now-opened >= 20000:
            counts["unconfirmed"] += 1
    return totals

import hashlib

archive_sources = {
    "eventos": history_path,
    "alertasTermicos": thermal_history,
    "telemetria": DATA / "wisdom-telemetria.jsonl",
    "cadastros": DATA / "wisdom-cadastros.jsonl",
}

def archive_pending(token):
    base = cloud_base.rsplit("/",1)[0] + "/historico"
    try:
        with urllib.request.urlopen(base+".json?shallow=true",timeout=6):
            raise PermissionError("public")
    except urllib.error.HTTPError as error:
        if error.code not in (401,403):
            raise
    progress_file = DATA/"wisdom-firebase-offsets.json"
    progress = json.loads(progress_file.read_text(encoding="utf8")) if progress_file.exists() else {}
    updates = {}
    for section, source in archive_sources.items():
        if not source.exists():
            continue
        offset = progress.get(section,0)
        with source.open("rb") as rows:
            rows.seek(offset if source.stat().st_size >= offset else 0)
            for _ in range(200):
                line = rows.readline()
                if not line.endswith(b"\n"):
                    break
                record = json.loads(line)
                identity = record.get("id") or json.dumps(record,sort_keys=True,ensure_ascii=False)
                key = hashlib.sha256(identity.encode()).hexdigest()
                updates[section+"/"+key] = record
                progress[section] = rows.tell()
    if updates:
        endpoint = base+".json?"+urllib.parse.urlencode({"auth":token})
        req = urllib.request.Request(endpoint,data=json.dumps(updates,allow_nan=False).encode(),method="PATCH",headers={"Content-Type":"application/json"})
        with urllib.request.urlopen(req,timeout=12):
            pass
        tmp = progress_file.with_suffix(".tmp")
        tmp.write_text(json.dumps(progress),encoding="utf8")
        tmp.replace(progress_file)

def firebase_sync():
    global cloud_message, cloud_view
    token = os.environ.get("CURUPIRA_RTDB_TOKEN")
    if not token:
        cloud_message = "Dados locais · Firebase sem credencial"
        return
    endpoint = cloud_base + "?" + urllib.parse.urlencode({"auth":token})
    while True:
        try:
            try:
                with urllib.request.urlopen(cloud_base+"?shallow=true",timeout=6):
                    raise PermissionError("public")
            except urllib.error.HTTPError as error:
                if error.code not in (401,403):
                    raise
            with urllib.request.urlopen("http://127.0.0.1:8765/api/local",timeout=4) as local:
                snapshot = json.load(local)
            archive_pending(token)
            snapshot["dailyOutcomes"] = daily_outcomes()
            request = urllib.request.Request(endpoint,data=json.dumps(snapshot,allow_nan=False).encode(),method="PUT",headers={"Content-Type":"application/json"})
            with urllib.request.urlopen(request,timeout=6):
                pass
            with urllib.request.urlopen(endpoint,timeout=6) as remote:
                view = json.load(remote)
            # RTDB omite listas vazias e valores nulos.
            view.setdefault("events",[])
            for key in ("config","thermal","device"):
                view.setdefault(key,{})
            cloud_view = view
            cloud_message = "Placa local · sincronização com Firebase ativa"
        except PermissionError:
            cloud_view = None
            cloud_message = "Dados locais · envio pausado por leitura pública no Firebase"
        except (OSError,ValueError,KeyError):
            cloud_view = None
            cloud_message = "Dados locais · Firebase indisponível ou acesso recusado"
        time.sleep(5)

import io
import socket
import secrets
from http.cookies import SimpleCookie
import qrcode
from qrcode.image.svg import SvgPathImage

mobile_token = secrets.token_urlsafe(32)
mobile_url = None
mobile_activity = {"scans":0,"pages":0,"updates":0,"firstSeen":0,"latestSeen":0,"lastUpdate":0}
mobile_lock=threading.Lock()

def serve_mobile():
    global mobile_url
    # Route selection only; UDP connect sends no application data.
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as probe:
        probe.connect(("1.1.1.1",80))
        address = probe.getsockname()[0]
    server = ThreadingHTTPServer((address,8766),MobileDashboard)
    mobile_url = f"http://{address}:8766/acesso/{mobile_token}"
    # Check the private page and its feed once before accepting mobile tests.
    def check_routes():
        opener=urllib.request.build_opener(urllib.request.ProxyHandler({}))
        try:
            with opener.open(mobile_url,timeout=5) as r:
                assert b'fetch(location.pathname+"/dados")' in r.read()
            with opener.open(mobile_url+"/dados",timeout=5) as r:
                assert "device" in json.load(r)
            with mobile_lock:mobile_activity["selfTest"]="ok"
        except Exception:
            with mobile_lock:mobile_activity["selfTest"]="failed"
    threading.Thread(target=check_routes,daemon=True).start()
    server.serve_forever()

def project_notifications(view):
    # The existing Telegram sender tails these local files; its source is now RTDB.
    # Keep the USB history for the previous period, and append only new cloud IDs.
    if not hasattr(project_notifications,"known"):
        known=set()
        if history_path.exists():
            for line in history_path.read_text(encoding="utf8").splitlines():
                try:known.add(json.loads(line).get("id"))
                except ValueError:pass
        project_notifications.known=known
    known=project_notifications.known
    events=[e for e in reversed(view["events"]) if e.get("id") and e["id"] not in known]
    cp=view["config"]
    if not cp.get("name"):return
    counted=set(config.get("counted",[]))
    for e in events:
        if e["type"]=="patient_confirmed":counted.add(e["id"])
    new=dict(config,**cp)
    new["counted"]=sorted(counted)
    if new!=config:persist(new)
    if events:
        with history_path.open("a",encoding="utf8") as journal:
            for e in events:
                print(json.dumps(e,ensure_ascii=False),file=journal)
                known.add(e["id"])

def read_direct():
    global cloud_view
    import firebase_direct
    baseline=None
    while True:
        try:
            if baseline is None:
                firebase_direct.seed()
                baseline=firebase_direct.rest("painel")[0] or {}
            view=firebase_direct.snapshot(baseline)
            with lock:
                project_notifications(view)
                cloud_view=view
        except (OSError,ValueError,KeyError):
            with lock:
                if cloud_view:
                    cloud_view=dict(cloud_view,online=False,cloud="Firebase indisponível · última leitura")
        time.sleep(1)

class Dashboard(BaseHTTPRequestHandler):
    def do_POST(self):
        if self.path != "/api/medicamento":
            return self.send_error(404)
        if self.headers.get_content_type() != "application/json":
            return self.send_error(415)
        try:
            size = int(self.headers.get("Content-Length",0))
            if not 0 < size <= 2048:
                raise ValueError()
            payload = json.loads(self.rfile.read(size))
            patient = payload.get("patient","").strip()
            if not 0 < len(patient) <= 80:
                raise ValueError()
            frequency = payload.get("dailyFrequency")
            fixed = payload.get("fixedTimes")
            times = payload.get("times",[])
            if type(frequency) is not int or not 1 <= frequency <= 2 or type(fixed) is not bool:
                raise ValueError()
            if not isinstance(times,list) or len(times) != (frequency if fixed else 0):
                raise ValueError()
            if any(not isinstance(t,str) or not re.fullmatch(r"(?:[01][0-9]|2[0-3]):[0-5][0-9]",t) for t in times) or len(set(times)) != len(times):
                raise ValueError()
            if frequency == 2:
                fixed,times=True,["06:00","18:00"]
            name = payload["name"].strip()
            limit = float(payload["limit"])
            if not 0 < len(name) <= 80 or not -40 <= limit <= 125:
                raise ValueError()
        except (TypeError,ValueError,KeyError,AttributeError):
            return self.send_error(400)
        with lock:
            if not DIRECT:update_inventory()
            quantity, minimum = payload.get("quantity"), payload.get("minimum")
            if any(type(v) is not int or v < 0 or v > 1000000 for v in (quantity,minimum)):
                return self.send_error(400)
            if not DIRECT and payload.get("previous") != config.get("quantity"):
                return self.send_error(409)
            capacity, light_limit = payload.get("capacity"),payload.get("lightLimit")
            if type(capacity) is not int or not max(1,quantity)<=capacity<=1000000 or type(light_limit) is not int or not 0<=light_limit<=65535:
                return self.send_error(400)
            new = dict(config,capacity=capacity,lightLimit=light_limit,dailyFrequency=frequency,fixedTimes=fixed,times=sorted(times),patient=patient,name=name,limit=limit,quantity=quantity,minimum=minimum)
            if DIRECT:
                import firebase_direct
                try:
                    if not firebase_direct.save_profile(new,payload.get("previous")):
                        return self.send_error(409)
                except (OSError,ValueError,KeyError):
                    return self.send_error(503)
                self.send_response(204);self.end_headers()
                return
            if "offset" not in new:
                new.update(offset=history_path.stat().st_size if history_path.exists() else 0,counted=[])
            temp = config_path.with_suffix(".tmp")
            temp.write_text(json.dumps(new),encoding="utf8")
            temp.replace(config_path)
            if config != new:
                public_fields = {k:new.get(k) for k in ("name","patient","limit","quantity","minimum","dailyFrequency","fixedTimes","times","capacity","lightLimit")}
                public_fields["at"] = round(time.time()*1000)
                with archive_sources["cadastros"].open("a",encoding="utf8") as journal:
                    print(json.dumps(public_fields),file=journal)
                thermal["high"] = False
            config.update(new)
        self.send_response(204)
        self.end_headers()

    def do_GET(self):
        if self.path == "/api/mobile-status" and not isinstance(self,MobileDashboard):
            with mobile_lock:
                body=json.dumps(mobile_activity).encode()
            mime="application/json"
        elif self.path == "/qr.svg" and not isinstance(self,MobileDashboard):
            if not mobile_url:
                return self.send_error(503)
            output = io.BytesIO()
            qrcode.make(mobile_url,image_factory=SvgPathImage).save(output)
            body,mime = output.getvalue(),"image/svg+xml"
        elif self.path == "/":
            body = (ROOT / "dist" / "wisdom-local.html").read_bytes()
            mime = "text/html; charset=utf-8"
        elif DIRECT and self.path in ("/api/wisdom","/api/local"):
            with lock:
                if cloud_view is None:return self.send_error(503)
                body=json.dumps(cloud_view).encode()
            mime="application/json"
        elif self.path in ("/api/wisdom","/api/local"):
            snapshot = DATA / "wisdom-estado.json"
            try:
                device = json.loads(snapshot.read_text(encoding="utf8"))
                seen = snapshot.stat().st_mtime
            except (OSError, ValueError):
                device, seen = {}, 0
            events = []
            history = DATA / "wisdom-acoes.jsonl"
            if history.exists():
                with history.open(encoding="utf8") as rows:
                    for row in deque(rows, maxlen=100):
                        try:
                            events.append(json.loads(row))
                        except ValueError:
                            continue
            with lock:
                if thermal_history.exists():
                    with thermal_history.open(encoding="utf8") as rows:
                        events.extend(json.loads(row) for row in deque(rows,maxlen=100))
                events.sort(key=lambda e: e.get("at") or __import__("datetime").datetime.fromisoformat(e["receivedAt"]).timestamp()*1000,reverse=True)
                body = json.dumps(dict(device=device,online=time.time()-seen<15,seen=seen,events=events[:100],config={k:config.get(k) for k in ("patient","name","limit","quantity","minimum","dailyFrequency","fixedTimes","times","capacity","lightLimit")},thermal=thermal)).encode()
            if self.path == "/api/wisdom":
                view = json.loads(body)
                view["dailyOutcomes"] = daily_outcomes()
                view["cloud"] = cloud_message
                body = json.dumps(view).encode()
            mime = "application/json"
        else:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Type", mime)
        self.send_header("Cache-Control","no-store")
        self.end_headers()
        self.wfile.write(body)

class MobileDashboard(Dashboard):
    def log_message(self,*args):
        pass  # The access link contains a credential.

    def do_POST(self):
        self.send_error(405)

    def do_GET(self):
        route="/acesso/"+mobile_token
        if secrets.compare_digest(self.path,route):
            with mobile_lock:
                if self.client_address[0]!=self.server.server_address[0]:mobile_activity["scans"]+=1
            page=(ROOT/"dist"/"wisdom-local.html").read_text(encoding="utf8")
            page=page.replace('fetch("/api/wisdom")','fetch(location.pathname+"/dados")')
            body=page.encode()
            self.send_response(200)
            self.send_header("Content-Type","text/html; charset=utf-8")
            self.send_header("Content-Length",str(len(body)))
            self.send_header("Cache-Control","no-store")
            self.send_header("Referrer-Policy","no-referrer")
            self.end_headers()
            self.wfile.write(body)
            self.path="/"
        elif secrets.compare_digest(self.path,route+"/dados"):
            self.path="/api/wisdom"
            super().do_GET()
        else:
            return self.send_error(403)
        if self.client_address[0]==self.server.server_address[0]:return
        with mobile_lock:
            if self.path=="/":
                mobile_activity["pages"]+=1
            else:
                mobile_activity["updates"]+=1
                mobile_activity["lastUpdate"]=time.time()
                try:
                    seen=(DATA/"wisdom-estado.json").stat().st_mtime
                    if not mobile_activity["firstSeen"]:mobile_activity["firstSeen"]=seen
                    mobile_activity["latestSeen"]=seen
                except OSError:
                    pass

threading.Thread(target=serve_mobile,daemon=True).start()
threading.Thread(target=read_direct if DIRECT else firebase_sync,daemon=True).start()
ThreadingHTTPServer(("127.0.0.1", 8765), Dashboard).serve_forever()










