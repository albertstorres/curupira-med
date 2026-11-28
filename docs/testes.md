# Roteiro de testes do Curupira Med

## Como iniciar a partir do GitHub

No Windows, instale o VS Code com PlatformIO IDE e abra um terminal PowerShell. Para a demonstração física, use uma RoboCore BlackBoard Wisdom, cabo USB de dados para gravação e uma rede Wi-Fi de 2,4 GHz com acesso à internet.

~~~powershell
git clone https://github.com/gilsonsystem/curupira-med.git
cd curupira-med
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe"
$py = "$env:USERPROFILE\.platformio\penv\Scripts\python.exe"
& $py -m pip install qrcode==8.2 pyserial
New-Item -ItemType Directory -Force data | Out-Null
if (!(Test-Path firmware/curupira_med/config.local.h)) {
    Copy-Item firmware/curupira_med/config.local.example.h firmware/curupira_med/config.local.h
}
& $pio run -e wisdom_firebase
~~~

A compilação funciona com o exemplo. Para conectar a placa, preencha o arquivo local com o Wi-Fi e a credencial autorizada da caixa. A bancada aceita a credencial temporária enquanto válida. Uma instalação permanente usa Firebase Authentication com a permissão da caixa. Os detalhes estão no [guia de conexão](../GUIA_FIREBASE_DIRETO.md). O repositório usa o projeto curupiracare; uma cópia destinada a outro projeto precisa dos endereços correspondentes no firmware e nos serviços Python.

~~~powershell
& $pio device list
# Substitua COM5 pela porta exibida para a Wisdom.
& $pio run -e wisdom_firebase -t upload --upload-port COM5
~~~

Para iniciar o painel, use a credencial de acesso ao Realtime Database fornecida pelo responsável pela bancada. Na primeira execução em outro computador, grave-a para o usuário atual do Windows com o comando abaixo. Se o arquivo já existir, use-o.

~~~powershell
if (!(Test-Path data/firebase-token.dpapi)) {
    Read-Host 'Credencial RTDB do painel' -AsSecureString | ConvertFrom-SecureString | Set-Content data/firebase-token.dpapi
}
.\tools\iniciar-dashboard.ps1
~~~

Abra [o painel local](http://127.0.0.1:8765/). Mantenha esse terminal aberto. No modo Wi-Fi, a placa envia ao Firebase diretamente e busca o cadastro mesmo com o navegador fechado. O painel e o envio ao Telegram dependem dos respectivos serviços do notebook. A USB pode fornecer energia; o registrador serial não faz parte deste modo.

**Telegram opcional.** Em outro PowerShell na raiz do projeto, prepare a conversa de teste e inicie o bot. Quem recebe os avisos deve ter iniciado a conversa com o bot. Os comandos de configuração abaixo só criam arquivos se estiverem ausentes.

~~~powershell
if (!(Test-Path data/telegram-token.dpapi)) {
    Read-Host 'Token do bot' -AsSecureString | ConvertFrom-SecureString | Set-Content data/telegram-token.dpapi
}
if (!(Test-Path data/telegram-chat.txt)) {
    Read-Host 'ID da conversa de teste' | Set-Content data/telegram-chat.txt
}
.\tools\iniciar-telegram.ps1
~~~

## Antes de cada rodada

1. Use um cadastro fictício e uma conversa de Telegram de demonstração. Anote os limites atuais de luz e temperatura. Combine quem observará a placa, o painel e o celular.
2. Para testar as duas confirmações em sequência, reserve **duas unidades** no estoque e **duas confirmações disponíveis** no limite diário. Uma unidade de estoque é consumida por confirmação. A capacidade da caixa e o saldo atual são campos distintos.
3. Em outro terminal na raiz, execute o teste de leitura. Ele espera até 90 segundos por uma amostra mais nova e compara cadastro e estoque do Firebase com os valores devolvidos pela placa. Retorna código 0 ao passar e 1 ao falhar. Pode ser repetido sem gerar uma tomada.

~~~powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" tools/verificar_painel.py
~~~

## Testes de aceitação na bancada

Execute na ordem abaixo. Marque **passou**, **falhou** ou **não executado** para cada linha. Anote horário, estoque antes/depois e evidência observada.

| Caso | Ação | Resultado esperado |
|---|---|---|
| 1. Cadastro nos dois sentidos | Salve um nome fictício identificável no painel. Aguarde a próxima leitura e execute o teste automático. | O visor recebe o cadastro, o painel lê o nome do Firebase e o teste passa. |
| 2. Gesto e botão | Com a caixa apoiada, passe a mão da direita para a esquerda. Após “Caixa aberta”, pressione o botão em até 20 s. | Uma confirmação pelo botão na linha do tempo, gráfico no prazo e estoque de 2 para 1. Um segundo toque fora do ciclo preserva o saldo. |
| 3. Atraso e palmas | Abra outro ciclo. Aguarde 20 s, observe o vermelho e o tom contínuo. Passe a mão novamente da direita para a esquerda para silenciar, aguarde um segundo e bata duas palmas perto do microfone, com cerca de meio segundo de intervalo. | O visor e a luz vermelha indicam atraso; o painel registra o prazo esgotado. Até a confirmação, o ciclo aparece sem confirmação. Após as palmas, aparece confirmado com atraso e o saldo passa de 1 para 0. Verifique também o Telegram se habilitado. |
| 4. Estoque e reposição | Cadastre capacidade 4, mínimo 1 e saldo 1. Observe a placa e depois reponha para 4 no campo de estoque. | Com 1 unidade, aviso de compra e um segmento de 25%. Com 4, quatro segmentos e alerta de estoque baixo encerrado. O formulário, o cartão e a placa convergem para 4. |
| 5. SOS | Baixe o controle a 20% ou menos, suba a pelo menos 90% e mantenha por um segundo. | Um pedido de ajuda no painel e no Telegram. Manter o controle no máximo não repete o pedido; baixá-lo rearma o SOS. |
| 6. Inclinação | Sem passar a mão sobre o sensor, incline a placa cerca de 60° por oito segundos e retorne à horizontal. | Alerta de caixa inclinada, sem abertura de retirada nem baixa. Abaixo de 30°, um novo episódio pode ser detectado. |
| 7. Luz | Com limite de luz ativo, ilumine o sensor por dez segundos. Afaste a lanterna ou sombreie o sensor. | Acima do limite por cinco segundos, alerta de possível exposição ao sol. Abaixo de 90% do limite, registro de normalização. |
| 8. Temperatura e umidade | Observe os valores; para exercitar o alerta, ajuste temporariamente o limite abaixo da temperatura estável. Aguarde mais de um minuto e depois restaure o limite. | O painel mostra °C e umidade relativa em %. A média pode disparar aviso no painel; temperatura sustentada acima do limite por 60 s gera o evento da placa. |
| 9. Horário e limite diário | Em uma rodada separada, configure uma administração com horário fixo alguns minutos à frente. Aguarde com o relógio sincronizado. Após alcançar o limite diário, tente nova abertura. | Lembrete no horário e bloqueio de abertura após o limite. Para duas administrações, a versão da aula usa 06:00 e 18:00. |
| 10. Consulta móvel | No mesmo Wi-Fi, abra o QR atual no notebook, escaneie-o e mantenha o painel aberto enquanto ocorre um alerta. | Notebook e celular mostram o evento; o celular é de consulta. Ao reiniciar o servidor, gere um novo QR. |

## Se um teste falhar

- **Painel offline:** confira a alimentação, o Wi-Fi de 2,4 GHz e a validade da credencial. O painel sinaliza ausência de leitura recente após 20 s. Compare duas marcas de tempo de `direto/device/receivedMs` para verificar se os envios retornaram.
- **Gesto ou palmas sem resposta:** confirme primeiro a abertura no visor. Deixe a placa apoiada e o botão solto para testar as palmas. Veja na linha do tempo qual entrada confirmou a retirada.
- **Estoque divergente:** anote o saldo antes da abertura e o identificador da confirmação. Compare `direto/profile/quantity`, o cartão e `direto/device/saldoVisor` após nova telemetria. Uma abertura ou alerta sozinho mantém o saldo.
- **QR ou Telegram sem resposta:** para o QR, confira a mesma rede, a porta TCP 8766 e se o Wi-Fi permite comunicação entre dispositivos. Para Telegram, confira o serviço, a conversa configurada e a chegada do evento ao Firebase.
- Ao finalizar, restaure os limites, horários e estoque combinados para a aula. Preserve o histórico se ele for a evidência do teste.

## Ensaio mecânico e sonoro isolado

No ambiente wisdom_firebase, envie TEST_SERVO pela serial a 115200 baud, com final de linha LF. Aguarde SERVO_TEST_READY. Esse modo exercita a tampa sem registrar administração nem consumir estoque.

| Ação na bancada | Evidência a conferir |
|---|---|
| Apoiar a caixa e passar a palma da direita para a esquerda | Tampa abre (servo D25, pulso de 1000 µs), um bip curto no buzzer passivo D33 e mensagem SERVO_TEST_OPEN na serial. |
| Deixar a caixa aberta por 20 s | Cronometrar desde a abertura. O som passa a contínuo e persiste até o fechamento ou até repetir o gesto para silenciar antes das palmas. |
| Apertar o botão. Para testar a alternativa, rearmar TEST_SERVO, abrir por gesto, esperar um segundo e bater duas palmas separadas por meio segundo | Tampa retorna ao ponto fechado (1750 µs), tom contínuo cessa e soam dois bipes. Conferir o encaixe visualmente. |
| Comparar saldo e histórico antes e depois | Mesmo saldo e nenhuma administração criada pelo ensaio. |

No fluxo normal, repita os casos 2 e 3 da tabela anterior. Durante os bipes, mantenha as mãos paradas e confira que o microfone não confirma sozinho. Observe LED, visor, método, horário e saldo em cada confirmação. O firmware conhece o comando do servo. A posição física da tampa é verificada na bancada.
