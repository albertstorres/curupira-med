# Arquitetura do Curupira MED

Versão do documento: 0.0.3

## 1. Visão geral

O ESP32 envia tudo ao Firebase, o dashboard consome os dados do Firebase e o dashboard envia as mensagens ao Telegram.

```mermaid
flowchart TB
    L["Usuário local (idoso)<br/>gesto, botão, palmas, slider, OLED, LEDs"]
    W["BlackBoard Wisdom (ESP32)<br/>sensores, atuadores e regras locais"]
    F["Firebase Realtime Database<br/>autenticação, estado atual e histórico"]
    D["Dashboard web<br/>tempo real, histórico, cadastro e comandos"]
    T["Telegram (bot)<br/>aviso ao familiar"]
    R["Familiar / cuidador"]

    L <-->|"interação e sinalização"| W
    W -->|"leituras, eventos e estado"| F
    F -->|"comandos e configuração"| W
    F -->|"leitura em tempo real"| D
    D -->|"comandos e configuração"| F
    D -->|"mensagens de alerta"| T
    D --> R
    T --> R
```

Observações:

- O firmware também traz um cliente MQTT (`curupira/box-01/{config,command,ack,event,status}`) que não faz parte do fluxo descrito acima.

## 2. Componentes

| Componente | Local | Responsabilidade |
|------------|-------|------------------|
| Firmware | `firmware/curupira_wisdom/main.cpp` | Lê sensores, controla LED RGB, OLED e bar graph, executa as regras (lembrete, abertura por gesto, confirmação por botão ou palmas, atraso, limite diário, alertas de temperatura, luz, inclinação, ruído e SOS), mantém fila de eventos e guarda a configuração em NVS |
| Configuração local | `firmware/curupira_med/config.local.h` (ignorado pelo Git) | SSID e senha do Wi-Fi; modelo em `config.local.example.h` |
| Firebase | `database.rules.json` | Armazena estado atual e histórico, e aplica as regras de acesso |
| Dashboard | `dist/wisdom-local.html`, `tools/dashboard_usb.py` | Exibe os dados em tempo real, cadastra medicamento e estoque e envia comandos |
| Telegram | Dashboard | Envia ao familiar as mensagens de alerta |

## 3. Hardware e uso

| Recurso | Pino/endereço | Uso |
|---------|---------------|-----|
| OLED SSD1306 128x32 | I2C (SDA 21, SCL 22), 0x3C/0x3D | Telas de repouso, abertura, confirmação, atraso |
| APDS-9960 (gesto, proximidade, luz) | I2C | Gesto abre a caixa; luz acima do limite indica exposição ao sol |
| HTU21D | I2C | Temperatura e umidade; alerta térmico |
| Botão | GPIO 27 (pull-up, debounce 40 ms) | Confirma a tomada |
| Sensor de som | GPIO 36 (ADC) | Confirmação da tomada por duas palmas (acessibilidade); aviso de ruído alto |
| Potenciômetro deslizante | GPIO 39 (ADC) | Pedido de ajuda (SOS) |
| LED RGB | GPIO 19 (R), 23 (G), 18 (B), PWM 8 bits | Azul: pronto; azul piscando: lembrete; vermelho: atraso |
| Acelerômetro MMA8452Q | I2C (0x1C/0x1D) | Movimento e inclinação da caixa |
| Bar graph de LEDs | GPIO 13, 4, 16, 17 | Nível do estoque; os LEDs se apagam conforme a quantidade diminui |

## 4. Fluxos principais

### Lembrete, abertura e confirmação

```mermaid
sequenceDiagram
    participant U as Usuário
    participant W as Placa
    participant F as Firebase
    participant D as Dashboard
    participant T as Telegram

    W->>W: horário programado
    W->>U: LED azul piscando + OLED "Lembrete"
    W->>F: evento scheduled_reminder
    U->>W: gesto sobre a caixa
    W->>F: evento box_open
    alt botão ou palmas em até 20 s
        U->>W: pressiona o botão (ou bate palmas)
        W->>F: evento patient_confirmed
    else sem confirmação
        W->>U: LED vermelho + OLED "ATENÇÃO"
        W->>F: evento late
    end
    F->>D: estado e eventos em tempo real
    D->>T: mensagem de alerta (atraso)
```

### Comandos e configuração

1. O dashboard grava o comando ou a configuração no Firebase.
2. A placa lê o dado e o valida (`revision` não menor que a atual, `graceSeconds` entre 10 e 3600, no máximo 1 agendamento e `temperatureMax` entre 0 e 60).
3. A placa ignora comandos com `id` igual ao último executado.
4. A placa confirma a execução no Firebase, e o dashboard exibe a confirmação.

## 5. Modelo de dados

### Evento

```json
{
  "version": 2,
  "id": "wisdom-1a2b3c-7",
  "deviceId": "box-01",
  "occurrenceId": "wisdom-1a2b3c-6",
  "type": "box_open",
  "slot": 1,
  "label": "Medicamento de exemplo",
  "simulated": false,
  "source": "wisdom_gesture",
  "at": 1764345600000
}
```

Tipos de evento: `started`, `scheduled_reminder`, `box_open`, `patient_confirmed`, `late`, `access`, `daily_limit`, `clock_pending`, `temperature_high`, `temperature_normal`, `box_tilted`, `box_moved`, `light_high`, `light_normal`, `noise_high`, `emergency_requested`. Campos extras por tipo: `quantityTaken` (`patient_confirmed`), `tiltDegrees` (`box_tilted`), `lightRaw` (`light_*`), `soundRaw` (`noise_high`). A origem da confirmação aparece em `source` (`wisdom_button` ou `wisdom_claps`). O campo `at` é 0 enquanto o relógio não estiver sincronizado.

### Estado (a cada 5 s)

Campos principais: `temperatureC`, `humidityPct`, `lightRaw`, `brightAlert`, `tiltDegrees`, `tiltAlert`, `movedRecently`, `soundRaw`, `noiseActive`, `clapPulses`, `sliderPercent`, `emergencyRaised`, `stockBars`, `stockPercent`, `capacity`, `saldoVisor`, `dailyCount`, `dailyLimit`, `clockSynced`, `configRevision`, `queueDropped`, `reminderActive`, `late`.

### Firebase Realtime Database

```
alertas/curupira_med/box_01/
  painel/                      estado atual, sobrescrito a cada 5 s
    config/                    cadastro: patient, name, limit, quantity, minimum,
                               dailyFrequency, fixedTimes, times, capacity, lightLimit
    dailyOutcomes/{AAAA-MM-DD}/  onTime, delayed, unconfirmed (tomadas por dia)
    device/                    último estado enviado pela placa (campos de "Estado") + receivedAt
    events/{0..99}             últimos 100 eventos, do mais recente para o mais antigo
    online                     true se o estado foi atualizado há menos de 15 s
    seen                       horário da última atualização (Unix, em segundos)
    thermal/                   mean (média de 60 s, °C), high (acima do limite), count (amostras)
  historico/                   gravação incremental; chave = sha256 do id do registro
    eventos/{hash}             eventos da caixa (campos de "Evento") + receivedAt
    alertasTermicos/{hash}     type = thermal_alert, at, label, mean, limit
    telemetria/{hash}          cada estado recebido (campos de "Estado") + receivedAt
    cadastros/{hash}           cada alteração de cadastro (campos de config) + at
```

Em `painel/events`, além dos eventos da placa, também entram os alertas térmicos (`thermal_alert`), gerados a partir da média de 60 s.

Diferenças em relação ao modelo sugerido na especificação do trabalho (`devices/{deviceId}/status|latest|history|events|commands|config`): `painel` faz o papel de `status` + `latest`, `historico/telemetria` equivale a `history` e `historico/eventos` equivale a `events`.

## 6. Frequências e regras de tempo

| Item | Intervalo/limite |
|------|------------------|
| Leitura do slider e da proximidade | 15 ms |
| Leitura da luz | 200 ms |
| Leitura do HTU21D | 3 s |
| Estado enviado ao Firebase | 5 s |
| Janela de confirmação da tomada | 20 s |
| Alerta térmico (temperatura acima do limite) | 60 s contínuos |
| Alerta de luz (leitura acima do limite) | 5 s contínuos |
| Alerta de inclinação (45° ou mais) | 5 s contínuos; reinicia ao voltar a menos de 30° |
| SOS pelo slider | baixar até 20%, subir a 90% ou mais e manter por 1 s |
| Palmas | duas palmas separadas por 160 ms a 950 ms |
| Dispositivo offline | sem atualização por mais de 15 s |

## 7. Segurança e regras de acesso

- O Firebase exige autenticação. Em `database.rules.json`, `alertas/curupira_med` só aceita leitura e escrita com `auth.token.curupira_box === 'box_01'`.
- Wi-Fi, token do Firebase e token do bot do Telegram ficam fora do repositório, e nenhum deles vai para o código do navegador.
- `config.local.h` é ignorado pelo Git. O repositório contém só `config.local.example.h` com valores fictícios.
