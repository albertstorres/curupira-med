"""Verificação de leitura do painel. Não modifica o cadastro nem o estoque."""
import json
import sys
import time
import urllib.request


def ler():
    with urllib.request.urlopen("http://127.0.0.1:8765/api/wisdom", timeout=8) as resposta:
        return json.load(resposta)


def validar():
    inicio = time.monotonic()
    inicial = ler()
    if inicial.get("transport") != "firebase":
        raise ValueError("O painel precisa estar no modo Firebase.")
    primeiro = inicial.get("device", {}).get("receivedMs", 0)
    while time.monotonic() - inicio < 90:
        painel = ler()
        placa = painel.get("device", {})
        cadastro = painel.get("config", {})
        if placa.get("receivedMs", 0) > primeiro and painel.get("online"):
            esperado = (cadastro.get("name"), cadastro.get("patient"), cadastro.get("quantity"))
            observado = (placa.get("nomeVisor"), placa.get("pacienteVisor"), placa.get("saldoVisor"))
            if all(valor is not None for valor in esperado) and observado == esperado:
                print("OK: nova telemetria Wi-Fi; paciente, medicamento e estoque conferem.")
                return
        time.sleep(2)
    raise ValueError("Sem nova telemetria com cadastro e saldo correspondentes em 90 segundos.")


if __name__ == "__main__":
    try:
        validar()
    except (OSError, ValueError) as erro:
        print("Falha na verificação:", erro, file=sys.stderr)
        sys.exit(1)
