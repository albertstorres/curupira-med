"""Entrega alertas novos da bancada a uma conversa Telegram autorizada."""
import json
import os
import time
import urllib.error
import urllib.request
from pathlib import Path
from datetime import datetime, timezone, timedelta

data = Path(__file__).resolve().parents[1] / "data"
statefile = data / "telegram-cursor.json"
logs = {"actions": data/"wisdom-acoes.jsonl", "thermal": data/"wisdom-temperatura.jsonl"}

def api(method, payload):
    url = "https://api.telegram.org/bot" + os.environ["CURUPIRA_TELEGRAM_TOKEN"] + "/" + method
    request = urllib.request.Request(url, data=json.dumps(payload).encode(), headers={"Content-Type":"application/json"})
    with urllib.request.urlopen(request, timeout=12) as response:
        result = json.load(response)
    if not result.get("ok"):
        raise ValueError("Envio recusado")
    return result["result"]

def send(message):
    return api("sendMessage", {"chat_id": os.environ["CURUPIRA_TELEGRAM_CHAT"], "text": "Curupira Med\n" + message})

def save(state):
    tmp = statefile.with_suffix(".tmp")
    tmp.write_text(json.dumps(state), encoding="utf8")
    tmp.replace(statefile)

def inventory():
    try:
        cfg=json.loads((data/"wisdom-medicamento.json").read_text(encoding="utf8"))
        if cfg.get("quantity") is not None and cfg.get("minimum") is not None:
            return cfg["quantity"], cfg["minimum"]
    except (OSError, ValueError):
        pass
    return None

brasilia = timezone(timedelta(hours=-3))

def event_time(event):
    stamp = event.get("at")
    if stamp:
        return datetime.fromtimestamp(stamp/1000, brasilia)
    if event.get("receivedAt"):
        return datetime.fromisoformat(event["receivedAt"]).astimezone(brasilia)
    return datetime.now(brasilia)

def notice(title, event=None):
    event = event or {}
    cfg = json.loads((data/"wisdom-medicamento.json").read_text(encoding="utf8"))
    patient = event.get("patient") or cfg.get("patient") or "Sem cadastro"
    drug = event.get("label") or cfg.get("name") or "Sem cadastro"
    quantity = cfg.get("quantity")
    stock = f"{quantity} unidade(s)" if quantity is not None else "Sem cadastro"
    when = event_time(event).strftime("%d/%m/%Y às %H:%M:%S")
    lines = [title, f"Paciente: {patient}", f"Medicamento: {drug}", f"Estoque atual: {stock}"]
    if event.get("type") == "patient_confirmed":
        lines.extend([f"Administração informada: {when} (Brasília)", f"Quantidade informada: {event.get('quantityTaken') or 1} unidade(s)"])
    else:
        lines.append(f"Alerta: {when} (Brasília)")
        if event.get("type") in ("late","scheduled_reminder"):
            lines.append("Administração: aguardando confirmação do paciente.")
    return send("\n".join(lines))

def run():
    stock = inventory()
    if statefile.exists():
        state=json.loads(statefile.read_text())
    else:
        state={key: path.stat().st_size if path.exists() else 0 for key,path in logs.items()}
        state["low"]=bool(stock and stock[0]<=stock[1])
        save(state)
    while True:
        try:
            for key,path in logs.items():
                if not path.exists(): continue
                with path.open("rb") as file:
                    file.seek(state[key] if state[key]<=path.stat().st_size else 0)
                    for line in file:
                        if not line.endswith(b"\n"): break
                        event=json.loads(line)
                        kind=event.get("type")
                        if kind=="late":
                            notice("Prazo de 20 segundos esgotado.", event)
                        elif kind=="patient_confirmed":
                            cfg=json.loads((data/"wisdom-medicamento.json").read_text(encoding="utf8"))
                            if cfg.get("quantity") is not None and event["id"] not in cfg.get("counted",[]):
                                break
                            notice("Tomada confirmada pelo paciente.", event)
                        elif kind=="temperature_high":
                            notice("Temperatura acima do limite cadastrado. Verifique a caixa.", event)
                        elif kind=="thermal_alert":
                            notice(f"Temperatura média de {event['mean']:.1f} °C, acima do limite de {event['limit']:g} °C.", event)
                        elif kind=="noise_high":
                            notice(f"Ruído elevado junto à caixa. Amplitude bruta: {event.get('soundRaw', 'indisponível')}.", event)
                        elif kind=="emergency_requested":
                            notice("SOS! O paciente acionou o controle de emergência. Entre em contato para verificar se houve queda ou se precisa de ajuda.", event)
                        elif kind=="box_tilted":
                            notice("Cuidado, a caixa inclinou! Coloque-a de volta na posição habitual.", event)
                        elif kind=="light_high":
                            notice(f"Possível exposição ao sol! Luz intensa sobre a caixa. Leitura bruta: {event.get('lightRaw', 'indisponível')}. Verifique o local.", event)
                        elif kind=="scheduled_reminder":
                            notice("Chegou o horário do lembrete cadastrado.", event)
                        state[key]=file.tell()
                        save(state)
            stock=inventory()
            if stock:
                low=stock[0]<=stock[1]
                if low and not state["low"]:
                    notice(f"Comprar medicamento. Estoque mínimo: {stock[1]} unidade(s).")
                if state["low"]!=low:
                    state["low"]=low
                    save(state)
            time.sleep(2)
        except urllib.error.HTTPError as error:
            delay=30
            if error.code==429:
                try: delay=max(delay,json.load(error).get("parameters",{}).get("retry_after",30))
                except ValueError: pass
            time.sleep(delay)
        except (OSError,ValueError):
            time.sleep(10)

if __name__=="__main__":
    run()


