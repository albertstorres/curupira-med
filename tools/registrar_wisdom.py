import datetime as dt
import json
from pathlib import Path
import time
import unicodedata
import winsound
import serial

folder = Path(__file__).resolve().parent.parent / "data"
folder.mkdir(exist_ok=True)
with serial.Serial("COM5", 115200, timeout=1) as port:
    def sync():
        port.write(f"TIME {int(time.time())}\n".encode())
    time.sleep(2)
    sync()
    while True:
        line = port.readline().decode("utf8", "replace").strip()
        if line.startswith("Curupira Med"):
            sync()
        try:
            item = json.loads(line)
        except ValueError:
            continue
        if isinstance(item, dict) and item.get("profile") == "wisdom_single":
            item["receivedAt"] = dt.datetime.now().astimezone().isoformat()
            with (folder / "wisdom-telemetria.jsonl").open("a",encoding="utf8") as journal:
                print(json.dumps(item,ensure_ascii=False),file=journal)
            (folder / "wisdom-estado.json").write_text(json.dumps(item), encoding="utf8")
            try:
                stock = json.loads((folder / "wisdom-medicamento.json").read_text(encoding="utf8"))
                patient = unicodedata.normalize("NFKD",stock.get("patient") or "").encode("ascii","ignore").decode()
                port.write(("PATIENT "+" ".join(patient.split())[:80]+"\n").encode())
                name = unicodedata.normalize("NFKD", stock.get("name","")).encode("ascii","ignore").decode()
                name = " ".join(name.split())[:80]
                port.write(f"NAME {name}\nBAL {stock.get('quantity', -1)}\n".encode())
                frequency = stock.get("dailyFrequency") or 2
                first = 360 if frequency == 2 else -1
                if frequency == 1 and stock.get("fixedTimes") and stock.get("times"):
                    hh,mm = map(int,stock["times"][0].split(":"))
                    first = hh*60+mm
                port.write(f"FIRST {first}\n".encode())
                port.write(f"FREQ {min(2,max(1,frequency))}\n".encode())
                low = stock.get("quantity") is not None and stock["quantity"] <= stock["minimum"]
                port.write(b"STOCK LOW\n" if low else b"STOCK OK\n")
            except (OSError, ValueError, KeyError):
                pass
            if not item.get("clockSynced"):
                sync()
        if not isinstance(item, dict) or "type" not in item:
            continue
        if item.get("type") == "patient_confirmed":
            try:
                profile = json.loads((folder / "wisdom-medicamento.json").read_text(encoding="utf8"))
                item["patient"] = profile.get("patient","")
                item["label"] = profile.get("name") or item.get("label")
            except (OSError, ValueError):
                pass
        item["receivedAt"] = dt.datetime.now().astimezone().isoformat()
        with (folder / "wisdom-acoes.jsonl").open("a", encoding="utf8") as out:
            print(json.dumps(item, ensure_ascii=False), file=out)
        if item.get("source") == "wisdom_confirmation_timeout" or item.get("type") == "scheduled_reminder":
            winsound.Beep(880, 350)








