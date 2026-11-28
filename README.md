<div align="center">

<img src="entrega/marca/icon-med.png" alt="Curupira Med" width="104" height="104" />

# Curupira Med

### A caixa de remédios que cuida de quem às vezes esquece

<p>
  <img src="https://img.shields.io/badge/BlackBoard%20Wisdom-ESP32-203c32?logo=espressif&logoColor=white" alt="ESP32" />
  <img src="https://img.shields.io/badge/PlatformIO-Arduino-347354?logo=platformio&logoColor=white" alt="PlatformIO" />
  <img src="https://img.shields.io/badge/Firebase-Realtime%20DB-bb5626?logo=firebase&logoColor=white" alt="Firebase" />
  <img src="https://img.shields.io/badge/Telegram-alertas-26A5E4?logo=telegram&logoColor=white" alt="Telegram" />
  <img src="https://img.shields.io/badge/Python-ponte%20%26%20painel-42816a?logo=python&logoColor=white" alt="Python" />
</p>

</div>

---

Protótipo acadêmico de uma caixa inteligente para um medicamento de uso contínuo, construído com a RoboCore BlackBoard Wisdom (ESP32). A caixa lembra o horário da dose, reconhece a abertura por gesto, recebe a confirmação da tomada pelo botão ou por duas palmas, controla o estoque e monitora as condições de armazenamento (temperatura, umidade, luz e inclinação). A placa envia estado e eventos pelo Wi-Fi diretamente ao Firebase Realtime Database. O familiar ou cuidador acompanha tudo em um painel web e recebe avisos pelo <img src="https://cdn.simpleicons.org/telegram/26A5E4" height="13" alt="Telegram" valign="middle" /> **Telegram**.

---

## 🖥️ Painel do cuidador

Captura da aplicação com dados fictícios para a aula.

<div align="center">
  <img src="docs/Painel_Curupira_Med.png" alt="Painel com a última administração, estoque, cuidados com a caixa e linha do tempo" width="760" />
</div>

---

## 🧠 Arquitetura

```mermaid
---
title: Arquitetura do Curupira Med
---
graph TB
    idoso([Usuário local])

    subgraph caixa[Caixa · BlackBoard Wisdom ESP32]
        sensores[Sensores<br/>gesto, botão, som, slider,<br/>HTU21D, luz, acelerômetro]
        firmware[Firmware<br/>regras locais e fila de eventos]
        atuadores[Atuadores<br/>OLED, LED RGB, bar graph]
        sensores --> firmware --> atuadores
    end

    subgraph nuvem[Nuvem]
        auth[Firebase Authentication]
        rtdb[(Realtime Database<br/>profile · device · telemetry · events)]
    end

    subgraph notebook[Notebook]
        painel[Servidor do painel<br/>127.0.0.1:8765]
        bot[Bot do Telegram]
    end

    familiar([Familiar ou cuidador])

    idoso <--> caixa
    firmware -->|login da caixa| auth
    firmware -->|HTTPS: estado a cada 5 s e eventos| rtdb
    rtdb -->|cadastro a cada 4 s| firmware
    painel <-->|leituras, eventos e cadastro| rtdb
    painel -->|registros em data/| bot
    painel -->|navegador ou celular via QR code| familiar
    bot -->|alertas| familiar
```

Os dados ficam em `alertas/curupira_med/box_01/direto/`: `profile` (cadastro), `device` (última leitura), `telemetry` (histórico de leituras) e `events` (eventos da caixa). Detalhes em [docs/arquitetura.md](docs/arquitetura.md) e no [guia do Firebase direto](GUIA_FIREBASE_DIRETO.md).

---

## 🗂️ Estrutura do repositório

| Caminho | Conteúdo |
|---|---|
| `platformio.ini` | Projeto PlatformIO (ambientes `wisdom_firebase`, padrão, e `wisdom`, modo USB) |
| `firmware/curupira_wisdom/` | Firmware da Wisdom e cliente HTTPS do Firebase |
| `firmware/curupira_med/config.local.example.h` | Modelo de credenciais locais (valores fictícios) |
| `dist/wisdom-local.html` | Interface web do painel do cuidador |
| `tools/` | Servidor do painel, bot do Telegram, registrador serial e teste de leitura |
| `database.rules.json` | Regras de acesso do Realtime Database |
| `docs/` | Especificação, arquitetura, roteiro de testes e imagens |
| `entrega/` | Histórias de usuário, roteiro da apresentação e pinagem da placa |

---

## ⚙️ Instalação

Pré-requisitos:

- Windows com VS Code, extensão PlatformIO IDE e Git (os scripts de inicialização são PowerShell).
- Driver USB CP2102 e um cabo micro USB de dados.
- RoboCore BlackBoard Wisdom e uma rede Wi-Fi de 2,4 GHz com acesso à internet.

No PowerShell:

```powershell
git clone https://github.com/gilsonsystem/curupira-med.git
cd curupira-med
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe"
$py  = "$env:USERPROFILE\.platformio\penv\Scripts\python.exe"
& $py -m pip install qrcode==8.2 pyserial
New-Item -ItemType Directory -Force data | Out-Null
```

---

## 🔧 Configuração

1. **Credenciais da placa.** Copie o modelo e preencha somente no seu computador. O arquivo `config.local.h` está no `.gitignore`.

   ```powershell
   Copy-Item firmware/curupira_med/config.local.example.h firmware/curupira_med/config.local.h
   ```

   Preencha `CURUPIRA_WIFI_SSID`, `CURUPIRA_WIFI_PASSWORD` e as credenciais do Firebase Authentication da caixa (`FIREBASE_WEB_KEY`, `FIREBASE_DEVICE_EMAIL`, `FIREBASE_DEVICE_PASSWORD`). O usuário do dispositivo precisa da custom claim `curupira_box: box_01`. O passo a passo está no [guia do Firebase direto](GUIA_FIREBASE_DIRETO.md).

2. **Compilar e gravar.**

   ```powershell
   & $pio run -e wisdom_firebase
   & $pio device list
   & $pio run -e wisdom_firebase -t upload --upload-port COM5   # use a porta listada
   ```

3. **Credencial do painel.** Grave a credencial de acesso ao Realtime Database, protegida pelo DPAPI do Windows:

   ```powershell
   Read-Host 'Credencial RTDB do painel' -AsSecureString | ConvertFrom-SecureString | Set-Content data/firebase-token.dpapi
   ```

4. <img src="https://cdn.simpleicons.org/telegram/26A5E4" height="15" alt="Telegram" valign="middle" /> **Telegram (opcional).** Quem recebe os avisos deve ter iniciado a conversa com o bot.

   ```powershell
   Read-Host 'Token do bot' -AsSecureString | ConvertFrom-SecureString | Set-Content data/telegram-token.dpapi
   Read-Host 'ID da conversa' | Set-Content data/telegram-chat.txt
   ```

5. **Regras do banco.** Publique o conteúdo de `database.rules.json` em Realtime Database → Regras, no console do Firebase.

Nenhuma senha, token ou chave fica no repositório. Se uma credencial vazar, revogue-a e gere outra.

---

## ▶️ Uso

Inicie o painel e, opcionalmente, o bot, cada um em um terminal na raiz do projeto:

```powershell
.\tools\iniciar-dashboard.ps1
.\tools\iniciar-telegram.ps1
```

Abra o painel em http://127.0.0.1:8765/. Pelo celular, na mesma rede Wi-Fi, use o QR code da seção "Abrir no celular". O navegador atualiza os dados a cada meio segundo, sem recarregar a página.

Na placa:

| Ação | Resultado |
|---|---|
| Passar a mão da direita para a esquerda sobre o sensor | Abre a caixa e inicia 20 s para confirmar a tomada |
| Pressionar o botão ou bater duas palmas (cerca de meio segundo de intervalo) | Confirma a tomada e desconta 1 unidade do estoque |
| Não confirmar em 20 s | LED vermelho, "ATENÇÃO" no visor e evento de atraso |
| Baixar o slider até 20% ou menos, subir até pelo menos 90% e manter por 1 s | Pedido de ajuda (SOS) no painel e no Telegram |
| Inclinar a caixa acima de 45° por 5 s | Alerta de caixa inclinada |
| Luz acima do limite cadastrado por 5 s | Alerta de exposição à luz forte |
| Temperatura acima do limite por 60 s | Alerta térmico |

O bar graph de 4 LEDs mostra o estoque em passos de 25% da capacidade cadastrada. No painel, o cuidador cadastra paciente, medicamento, horários, estoque, capacidade e limites, e acompanha a última administração, as administrações por dia e a linha do tempo de medicação e alertas.

---

## 🔌 Pinagem da Wisdom

<div align="center">
  <img src="entrega/wisdom-pinagem.png" alt="Pinagem da RoboCore BlackBoard Wisdom" width="560" />
</div>

---

## 🧪 Testes

O [roteiro de testes de bancada](docs/testes.md) traz os casos de aceitação, o procedimento e o resultado esperado. O teste automático de leitura compara o cadastro e o estoque do Firebase com o que a placa devolve:

```powershell
& $py tools/verificar_painel.py
```

---

## ⚠️ Limitações

- Um medicamento por caixa. A confirmação é declarada pelo usuário: a caixa não confere o comprimido retirado.
- Lembretes e limite diário dependem do relógio sincronizado por NTP. Sem sincronização, a abertura fica bloqueada.
- Sem internet, a placa continua funcionando localmente, mas a fila de eventos fica em RAM (12 posições). Desligamento ou fila cheia perdem eventos ainda não enviados (contador `queueDropped`).
- O painel e o bot do Telegram rodam no notebook. Com ele desligado, os dados continuam chegando ao Firebase, mas não há painel nem avisos.
- O painel não é publicado na web e os scripts de inicialização são apenas para Windows.
- Os comandos do painel para a placa se limitam ao cadastro (paciente, medicamento, horários, estoque e limites).
- O gráfico do painel mostra as administrações por dia. Não há gráficos históricos de temperatura, umidade e luz.
- O sensor de som fornece um nível relativo, sem calibração em dB.
- Temperatura medida pelo sensor da placa, que pode ser aquecido pela própria eletrônica.

---

## 👥 Autores

- Albert Torres — asbt@cesar.school
- Gilson — gsj2@cesar.school
- Lucas Gabriel de Brito Silva — lgbs@cesar.school
- Rodrigo Carvalho — rcc@cesar.school
- Silvio — srsf@cesar.school

---

## 🤖 Uso de IA generativa

A equipe usou **ChatGPT/Codex** (OpenAI) e **Claude/Claude Code** (Anthropic) como apoio na ideação, no desenvolvimento do firmware e do painel, na revisão de código e na redação da documentação. Todo o conteúdo gerado foi revisado, testado na bancada e é de responsabilidade da equipe.

---

## 📚 Documentos

- [Especificação](docs/especifica%C3%A7%C3%A3o.md)
- [Arquitetura e dados](docs/arquitetura.md)
- [Roteiro de testes](docs/testes.md)
- [História do usuário e arquitetura (PDF)](docs/Curupira_Med_Case.pdf)
- [Histórias de usuário](entrega/historias-de-usuario.md)
- [Histórias dos sensores e do SOS manual](entrega/Historias_dos_sensores.txt)
- [Roteiro da apresentação](entrega/Curupira_Med_Final_Roteiro.pdf)
- [Pinagem da Wisdom](entrega/wisdom-pinagem.png)
