"""Authenticated RTDB source for the Wi-Fi dashboard. Keeps the browser credential-free."""
import json
import os
import time
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone, timedelta

ROOT = "https://curupiracare-default-rtdb.firebaseio.com/alertas/curupira_med/box_01"
FIELDS = "patient name limit quantity minimum capacity lightLimit dailyFrequency fixedTimes times".split()

def rest(path, method="GET", value=None, headers=None):
    auth = urllib.parse.urlencode({"auth":os.environ["CURUPIRA_RTDB_TOKEN"]})
    request = urllib.request.Request(ROOT+"/"+path+".json?"+auth,
        data=None if value is None else json.dumps(value,allow_nan=False).encode(),
        headers={"Content-Type":"application/json",**(headers or {})},method=method)
    with urllib.request.urlopen(request,timeout=8) as response:
        return json.load(response),response.headers.get("ETag")

def save_profile(profile, previous):
    current, tag = rest("direto/profile",headers={"X-Firebase-ETag":"true"})
    current = current or {}
    if current.get("quantity")!=previous:
        return False
    current.update({k:profile.get(k) for k in FIELDS})
    try:
        rest("direto/profile","PUT",current,{"if-match":tag})
    except urllib.error.HTTPError as error:
        if error.code==412:return False
        raise
    return True

def seed():
    current,tag=rest("direto/profile",headers={"X-Firebase-ETag":"true"})
    if current is not None:return
    old,_=rest("painel/config")
    if old:
        try:rest("direto/profile","PUT",{k:old.get(k) for k in FIELDS},{"if-match":tag})
        except urllib.error.HTTPError as error:
            if error.code!=412:raise

def outcomes(events, initial):
    result={day:dict(v) for day,v in initial.items()}
    groups={}
    for e in events:
        if e.get("type") in ("box_open","patient_confirmed","late") and e.get("occurrenceId"):
            groups.setdefault(e["occurrenceId"],{})[e["type"]]=e.get("at",0)
    for g in groups.values():
        opened=g.get("box_open")
        if not opened:continue
        day=datetime.fromtimestamp(opened/1000,timezone(timedelta(hours=-3))).date().isoformat()
        v=result.setdefault(day,dict(onTime=0,delayed=0,unconfirmed=0))
        if g.get("patient_confirmed"):
            v["delayed" if "late" in g or g["patient_confirmed"]-opened>20000 else "onTime"]+=1
        elif "late" in g or time.time()*1000-opened>=20000:v["unconfirmed"]+=1
    return result

def snapshot(old):
    device=rest("direto/device")[0] or {}
    cfg=rest("direto/profile")[0] or {}
    events=list((rest("direto/events")[0] or {}).values())
    seen=device.get("receivedMs",0)/1000
    merged=sorted(events+old.get("events",[]),key=lambda e:e.get("at") or 0,reverse=True)
    return dict(config={k:cfg.get(k) for k in FIELDS},device=device,events=merged[:100],
        seen=seen,online=0<=time.time()-seen<20,
        dailyOutcomes=outcomes(events,old.get("dailyOutcomes",{})),
        thermal={"mean":device.get("temperatureMean"),"high":device.get("temperatureHigh",False)},
        cloud="Firebase · conexão direta da Wisdom por Wi-Fi",transport="firebase")
