# Curupira MED

Equipe: Albert Torres (asbt@cesar.school), Gilson (gsj2@cesar.school), Lucas Gabriel de Brito Silva (lgbs@cesar.school), Rodrigo Carvalho (rcc@cesar.school), Silvio (srsf@cesar.school) | Data: 28/11/2026 | Versão do documento: 0.0.2

## 1. Descrição

**Contexto.** Idosos que tomam medicamentos de uso contínuo dependem da memória para cumprir horários e doses, e a família raramente sabe se a dose foi tomada.

**Problema.** Esquecer uma dose, tomar duas vezes, deixar o estoque acabar ou guardar o remédio em local quente prejudica o tratamento, e quem cuida só descobre depois.

**Usuário-alvo.** O idoso (usuário local da caixa) e um familiar ou cuidador (usuário remoto, via dashboard).

**Solução proposta.** O Curupira MED é uma caixa de medicamento baseada na BlackBoard Wisdom (ESP32). A caixa avisa a hora de tomar o remédio (LED e visor OLED), detecta a abertura por gesto, pede a confirmação da tomada por botão ou por palma (acessibilidade para quem tem dificuldade de apertar o botão), controla o estoque, mostrando a quantidade de remédios na própria placa pelo bar graph de 4 LEDs (cada LED aceso representa 25% do estoque, e todos apagados indicam 0%; as luzes vão se apagando conforme o estoque diminui) e monitora as condições de armazenamento: temperatura, inclinação da caixa e luminosidade (para indicar se a caixa está exposta à luz solar). Um slider funciona como botão de pânico para pedir ajuda. Eventos, estoque e alertas são enviados para a nuvem (Firebase), onde o familiar acompanha, em um dashboard, se os remédios estão sendo tomados no horário certo, e também é notificado pelo Telegram quando algo estiver errado.

## 2. Ideação

Ideias consideradas (lista do grupo):

1. Cadastro de remédios e quantidade.
2. Visualização do estoque com LEDs.
3. Aviso luminoso na hora de tomar o remédio.
4. Alarme sonoro nos horários de tomar o remédio (descartada: a solução não possui alarme sonoro).
5. Dashboard para acompanhar se os remédios foram tomados no horário certo.
6. Avisos no Telegram de um familiar quando algo estiver errado.
7. Botão de pânico para pedir ajuda (implementado com o slider).
8. Status e alertas no visor (OLED).

Matriz de pontuação (1 a 5; **proposta inicial, ajustar conforme a votação real da equipe**):

| #   | Ideia                             | Valor | Viabilidade no tempo | Uso do hardware | Total |
| --- | --------------------------------- | :---: | :------------------: | :-------------: | :---: |
| 1   | Cadastro de remédios e quantidade |   5   |          4           |        2        |  11   |
| 2   | Estoque com LEDs (bar graph)      |   4   |          4           |        5        |  13   |
| 3   | Aviso luminoso (LED RGB)          |   5   |          5           |        4        |  14   |
| 4   | Alarme sonoro (descartada)        |   4   |          4           |        2        |  10   |
| 5   | Dashboard de adesão ao horário    |   5   |          4           |        3        |  12   |
| 6   | Aviso no Telegram                 |   4   |          3           |        1        |   8   |
| 7   | Botão de pânico (via slider)      |   3   |          4           |        3        |  10   |
| 8   | Status no visor OLED              |   4   |          5           |        5        |  14   |

**Justificativa da escolha.** Foram escolhidas as ideias 1, 2, 3, 5, 6, 7 e 8 como núcleo, porque atendem o problema central (lembrar, confirmar, acompanhar e pedir ajuda) e usam bem a placa. A ideia 6 (Telegram) leva o aviso até a família sem exigir que ela esteja olhando o dashboard, e a 7 reaproveita o slider como botão de pânico. A ideia 4 (alarme sonoro) foi descartada: a sinalização local fica por conta do LED RGB e do OLED.

## 3. O que a solução faz

- Lembra a hora do medicamento em horários programados, com LED RGB azul piscando e mensagem no OLED.
- Detecta a abertura da caixa por gesto e abre uma janela de 20 s para confirmação.
- Registra a confirmação da tomada pelo botão e desconta 1 unidade do estoque.
- Permite confirmar a tomada batendo palma, como alternativa de acessibilidade para pessoas com dificuldade de apertar o botão.
- Sinaliza atraso (confirmação não feita em 20 s): LED vermelho, "ATENÇÃO" no OLED.
- Bloqueia e registra tentativa de abertura acima do limite diário de doses.
- Mede temperatura e umidade e gera alerta quando a temperatura média passa do limite por mais de 60 s, com evento de retorno ao normal.
- Mostra no OLED nome do paciente, data/hora, progresso das doses do dia e aviso de estoque baixo.
- Cadastra medicamento, paciente, quantidade, estoque mínimo, frequência, horários e limite de temperatura no painel.
- Exibe no dashboard estado online/offline, eventos, alertas térmicos e resultado diário (no horário, atrasado, não confirmado).
- Sincroniza estado atual e histórico com o Firebase Realtime Database, com autenticação.
- Mantém lembretes e sinalização local funcionando sem internet, desde que o relógio já tenha sido sincronizado (NTP ou USB).
- Lê luminosidade e proximidade e as reporta na telemetria.
- Detecta luminosidade alta, indicando que a caixa está exposta à luz solar, e alerta o familiar.
- Detecta a inclinação da caixa e registra o evento.
- Permite pedir ajuda pelo slider, usado como botão de pânico, com sinalização na placa e aviso ao familiar.
- Notifica o familiar pelo Telegram em eventos importantes: confirmação atrasada, estoque baixo, temperatura alta, exposição à luz solar, inclinação da caixa e pedido de ajuda.
- Mostra a quantidade de remédios na própria placa pelo bar graph de 4 LEDs: cada LED aceso representa 25% do estoque (4 acesos = 100%, todos apagados = 0%), e as luzes vão se apagando conforme o estoque diminui.
- Usa ainda navegação de telas.

## 4. O que a solução não faz

- Não identifica qual medicamento foi retirado nem confere a dose física (a confirmação é declarada pelo usuário, no botão ou por palma).
- Não gerencia vários medicamentos por caixa: o perfil atual é de **1 medicamento**.
- Não oferece recomendação médica, interação medicamentosa nem substitui acompanhamento profissional.
- Não possui alarme sonoro: a sinalização local é visual (LED RGB e OLED).
- Não envia notificação por e-mail nem push; o canal externo é o Telegram.
- Não apresenta nível de ruído em dB (o sensor de som fornece apenas nível relativo, sem calibração). 
- Não aciona cargas de rede elétrica, servo ou relé.

## 5. Funcionalidades

| ID  | Funcionalidade                            | Prioridade | Sensores/atuadores                         | Versão                                                                | Critério de aceite                                                                                                                                                              |
| --- | ----------------------------------------- | ---------- | ------------------------------------------ | --------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| F01 | Lembrete por horário programado           | Alta       | Relógio (NTP/USB), LED RGB, OLED           | v0.2.0                                                           | No minuto programado, o LED RGB pisca em azul, o OLED mostra "Lembrete: abra caixa" e o evento `scheduled_reminder` é registrado, em até 1 s                                    |
| F02 | Detecção de abertura por gesto            | Alta       | APDS-9960 (gestos)                         | v0.2.0                                                           | Ao fazer um gesto sobre a caixa dentro do limite diário, o OLED mostra "Caixa aberta" com contagem regressiva de 20 s e o evento `box_open` é registrado                        |
| F03 | Confirmação da tomada por botão           | Alta       | Botão D27, OLED                            | v0.2.0                                                           | Com a caixa aberta, ao pressionar o botão, o OLED mostra "Tomada informada", o estoque diminui 1 unidade e o evento `patient_confirmed` é registrado                            |
| F04 | Alerta de atraso na confirmação           | Alta       | LED RGB, OLED                              | v0.2.0                                                           | Se o botão não for pressionado em 20 s após a abertura, o LED fica vermelho, o OLED mostra "ATENÇÃO" e o evento `late` é registrado                                             |
| F05 | Limite diário de doses                    | Média      | OLED                                       | v0.2.0                                                           | Ao abrir a caixa com o limite diário atingido, a abertura não inicia confirmação, o OLED mostra "Limite diário" e o evento `daily_limit` é registrado                           |
| F06 | Alerta de temperatura alta                | Alta       | HTU21D, OLED                               | v0.2.0                                                           | Com a temperatura acima do limite por 60 s, o evento `temperature_high` é registrado e o dashboard exibe o alerta; ao voltar a ≤ limite−1 °C, `temperature_normal` é registrado |
| F07 | Cadastro de medicamento e estoque         | Alta       | Dashboard                                  | v0.4.0                                                           | Ao salvar nome, paciente, quantidade, mínimo, frequência (1 ou 2) e horários válidos, os dados persistem após reiniciar o painel; dados inválidos retornam erro 400             |
| F08 | Estoque no bar graph e aviso de estoque baixo | Média      | Bar graph de LEDs, OLED                | v0.3.0              | O bar graph de 4 LEDs exibe o estoque em passos de 25% (4 LEDs acesos = 100%, 3 = 75%, 2 = 50%, 1 = 25%, todos apagados = 0%), apagando LEDs conforme a quantidade diminui, e atualiza após cada confirmação de tomada; com quantidade ≤ mínimo, o OLED mostra "Comprar remedio" |
| F09 | Brilho do LED pelo slider                 | Baixa      | Potenciômetro deslizante, LED RGB          | v0.2.0                                                           | Ao mover o slider, o brilho do LED RGB varia de forma contínua                                                                                                                  |
| F10 | Ajuste do limite de temperatura no slider | Média      | Potenciômetro deslizante, OLED             | v0.2.0                                                      | Ao mover o slider no modo de ajuste, o OLED mostra o novo limite e o valor passa a valer para o alarme                                                                          |
| F11 | Navegação entre telas no OLED             | Média      | Botão, gestos, OLED                        | v0.2.0                                                      | Botão ou gesto lateral alterna entre telas de leituras, alarmes e estado de Wi-Fi/nuvem                                                                                         |
| F12 | Detecção de inclinação da caixa           | Média      | Acelerômetro MMA8452Q                      | v0.3.0                                                      | Ao inclinar a caixa além do ângulo limite, o evento de inclinação é registrado e exibido no dashboard em até 5 s                                                                |
| F13 | Nível relativo de ruído                   | Baixa      | Sensor de som                              | v0.3.0                                                      | O pico de som acima do limiar gera evento registrado; o valor é exibido como nível relativo, sem dB                                                                             |
| F14 | Luminosidade e proximidade                | Baixa      | APDS-9960                                  | v0.2.0                                                           | `lightRaw` e `proximity` aparecem na telemetria a cada 5 s                                                                                                                      |
| F20 | Detecção de exposição à luz solar         | Média      | APDS-9960 (luz), OLED, LED RGB             | v0.3.0                                                      | Quando a luminosidade ficar acima do limite por tempo contínuo, o evento de exposição à luz é registrado e o dashboard indica caixa exposta à luz solar em até 5 s            |
| F21 | Botão de pânico pelo slider               | Alta       | Potenciômetro deslizante, LED RGB, OLED    | v0.3.0                                                      | Ao acionar o slider na posição de pânico, o evento é registrado, o OLED e o LED sinalizam o pedido e o dashboard exibe o alerta em até 5 s                                      |
| F22 | Notificação ao familiar pelo Telegram     | Alta       | Dashboard, Telegram (bot), Firebase RTDB   | v1.0.0 | Ao ocorrer atraso, estoque baixo, temperatura alta, luz solar, inclinação ou pânico, o dashboard envia a mensagem e o familiar a recebe no Telegram em até 30 s                  |
| F23 | Confirmação da tomada por palma           | Alta       | Sensor de som, OLED                        | v0.3.0                                                      | Com a caixa aberta, ao bater palma (pico de som acima do limiar), o OLED mostra "Tomada informada", o estoque diminui 1 unidade e o evento `patient_confirmed` é registrado com origem palma |
| F15 | Estado online/offline                     | Alta       | Dashboard                                  | v0.4.0                                                           | Sem atualização do estado por mais de 15 s, o dashboard exibe o dispositivo como offline                                                                                        |
| F16 | Histórico e resultado diário              | Alta       | Firebase RTDB                              | v0.3.0                                                           | Eventos, alertas, telemetria e cadastros (com data e hora) aparecem sob `historico/` no console do Firebase; o painel mostra no horário/atrasado/não confirmado por dia         |
| F17 | Envio de estado atual à nuvem             | Alta       | Firebase RTDB                              | v0.3.0                          | O ESP32 atualiza o estado em `painel` no Firebase a cada 5 s, com a placa conectada                                                                                             |
| F18 | Comandos do dashboard com confirmação     | Alta       | Dashboard, Firebase RTDB                   | v1.0.0                                                      | Ao enviar o comando, a placa o lê no Firebase, o executa uma única vez e o dashboard mostra a confirmação de execução                                                           |
| F19 | Operação local sem internet               | Alta       | Placa                                      | v0.2.0                                                           | Com o Wi-Fi desligado e o relógio sincronizado, F01 a F06 continuam funcionando e eventos ficam na fila (até 16) para reenvio                                                   |

## 6. Interfaces

### Local (BlackBoard Wisdom)

Mapa de telas do OLED 128x32 (estado atual do firmware):

| Estado              | Conteúdo exibido                                                                                                                                                                                                                     |
| ------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Repouso             | Nome do medicamento (rola se > 21 caracteres); "Oi, \<paciente\>!"; data e hora (ou "Sincronizando hora"); linha de estado: "Aguardando relogio", "Lembrete: abra caixa", "Comprar remedio" ou "n/limite ABRA A CAIXA" / "Concluido" |
| Caixa aberta        | "Caixa aberta", "Pressione o botao", "Restam N s"                                                                                                                                                                                    |
| Confirmada (5 s)    | "Tomada informada", "Quantidade: 1 unidade", "Estoque: N un."                                                                                                                                                                        |
| Atrasada            | "ATENÇÃO", "Prazo esgotado"                                                                                                                                                                                                          |
| Limite diário (5 s) | "Limite diario"                                                                                                                                                                                                                      |

Também há telas de leituras (temperatura, umidade, luz), alarmes e estado de Wi-Fi/nuvem, com navegação por botão e gestos.

| Elemento             | Função                                                                                       |
| -------------------- | -------------------------------------------------------------------------------------------- |
| Gesto (APDS-9960)    | Abre a caixa e inicia a janela de confirmação; navegação entre telas               |
| Botão D27            | Confirma a tomada do medicamento; navegação/confirmação de menu                    |
| Palma (sensor de som) | Confirma a tomada sem usar as mãos no botão, para acessibilidade                  |
| Slider (POT, GPIO39) | Ajusta o brilho do LED RGB; botão de pânico; ajuste do limite de temperatura  |
| LED RGB              | Azul fixo: pronto/aguardando; azul piscando: hora do remédio; vermelho: confirmação atrasada |
| Bar graph de LEDs    | 4 LEDs, 25% do estoque cada (4 acesos = 100%, todos apagados = 0%); as luzes se apagam conforme a quantidade diminui |

### Remota (dashboard)

Esboço (painel local em `http://127.0.0.1:8765`, com visão do Firebase):

```
+--------------------------------------------------------------+
| Curupira MED - box-01        [ONLINE]   Dados do Firebase    |
+------------------------+-------------------------------------+
| Medicamento: <nome>    | Temperatura: 24,5 C  Umidade: 60 %  |
| Paciente: <nome>       | Limite: 30 C   Alerta térmico: não  |
| Estoque: 28 (mín. 5)   | Doses hoje: 1/2                     |
+------------------------+-------------------------------------+
| Resultado diário: no horário | atrasado | não confirmado     |
+--------------------------------------------------------------+
| Eventos recentes (data/hora, tipo, medicamento)              |
+--------------------------------------------------------------+
| Cadastro: nome, paciente, quantidade, mínimo, frequência,    |
|           horários, limite de temperatura        [Salvar]    |
+--------------------------------------------------------------+
```

Lista de comandos:

| Comando                                                                  | Origem → destino                         |
| ------------------------------------------------------------------------ | ---------------------------------------- |
| `config` (revisão, carência, horário do lembrete, limite de temperatura) | Dashboard → Firebase → placa              |
| `demo_start` (slot 1)                                                    | Dashboard → Firebase → placa              |
| Cor do LED RGB                                                           | Dashboard → Firebase → placa              |
| Mensagem no OLED                                                         | Dashboard → Firebase → placa              |
| Limite de alarme                                                         | Dashboard → Firebase → placa              |
| Confirmação de execução                                                  | Placa → Firebase → dashboard              |

## 7. Arquitetura e dados

Diagrama e detalhes em [arquitetura.md](arquitetura.md). Resumo:

- **Fluxo:** BlackBoard Wisdom (ESP32) → Firebase Realtime Database → dashboard. A placa envia leituras, eventos e estado direto ao Firebase, e o dashboard consome os dados do Firebase.
- **Comandos e configuração:** o dashboard grava no Firebase e a placa lê de lá.
- **Telegram:** o dashboard é responsável por enviar as mensagens ao Telegram (bot), a partir dos alertas lidos do Firebase.

**Estrutura do banco (Firebase RTDB):**

```
alertas/curupira_med/box_01/
  painel/                    estado atual, sobrescrito a cada 5 s
    config/                  cadastro (paciente, medicamento, limites, estoque, horários)
    dailyOutcomes/{data}/    onTime, delayed, unconfirmed
    device/                  último estado da placa (leituras e flags)
    events/                  últimos 100 eventos
    online                   true se atualizado há menos de 15 s
    seen                     horário da última atualização (Unix, s)
    thermal/                 mean, high, count (média térmica de 60 s)
  historico/                 uma chave por registro (sha256 do id)
    eventos/{hash}           eventos da caixa (at, type, label, occurrenceId, source)
    alertasTermicos/{hash}   (at, mean, limit, label)
    telemetria/{hash}        leituras a cada 5 s (receivedAt, temperatureC, humidityPct, ...)
    cadastros/{hash}         alterações de cadastro (at, name, patient, limit, quantity, ...)
```

**Frequência de envio:** a placa envia o estado ao Firebase a cada 5 s (RF04); sensor de luz/proximidade lido a cada 15 ms a 200 ms; HTU21D lido a cada 3 s. O histórico de telemetria acompanha o intervalo de 5 s do estado, e os eventos (gesto, botão, palmas, SOS, inclinação) são registrados assim que ocorrem, para não serem perdidos entre uma amostra e outra.

**Regras de acesso:** o acesso ao banco exige autenticação. As regras em `database.rules.json` liberam leitura e escrita em `alertas/curupira_med` apenas para quem tem o token com a claim `curupira_box = box_01`. O token e as credenciais de Wi-Fi não ficam no repositório (`config.local.h` é ignorado pelo Git, e o repositório traz só `config.local.example.h`). O token do bot do Telegram também fica fora do repositório e do código do navegador.

**Decisões de projeto:**

- **Offline:** o dispositivo é considerado offline se o estado não for atualizado há mais de 15 s.
- **Duplicidade de comandos:** cada comando tem um `id`; a placa ignora o id igual ao último executado, e `config` só é aceito se a revisão não for menor que a atual.
- **Idempotência no histórico:** cada registro é gravado com chave única do seu id, então reenvios não duplicam dados.
- **Limite que prevalece:** o definido no dashboard (versão mais recente por revisão). A regra para o ajuste feito pelo slider na placa será definida quando F10 for concluída.

## 8. Riscos e plano B

| Risco                                                                              | Impacto                            | Plano B                                                                                                      |
| ---------------------------------------------------------------------------------- | ---------------------------------- | ------------------------------------------------------------------------------------------------------------ |
| Dependência do dashboard para o Telegram (se o dashboard estiver fora do ar, não há aviso) | Familiar não é avisado de atrasos e do pânico | Alertas continuam registrados no Firebase e sinalizados na placa (LED e OLED) |
| Relógio sem NTP                                                                    | Lembretes não disparam             | Garantir Wi-Fi com acesso ao NTP antes da demonstração                                                       |
| Rede Wi-Fi 2,4 GHz indisponível no local                                           | Sem nuvem, dashboard e Telegram    | Placa segue autônoma (F19); eventos ficam na fila e são reenviados na reconexão                              |
| Fila de eventos cheia (16) sem rede                                                | Perda de eventos (só no serial)    | Contador `queueDropped` na telemetria; reduzir tempo offline                                                 |
| Id do último comando guardado só em RAM                                            | Comando pode repetir após reinício | Persistir o último id em NVS                                                                       |
| Sensores adicionais (acelerômetro, som, bar graph, telas) não concluídos até 15:30 | Requisitos RF01/RF03 incompletos   | Priorizar fluxo completo (sensor → nuvem → dashboard → comando → atuador); registrar pendências no CHANGELOG |
| Vazamento de credencial (token do Firebase ou do bot do Telegram)                  | Acesso indevido ao banco ou ao bot | Revogar/trocar a credencial; mantê-la fora do Git e do navegador                                             |
| Temperatura lida por sensor aquecido pela própria placa                            | Falsos alertas                     | Limite configurável e média de 60 s                                                                          |

## 9. Aprimoramentos futuros

- Notificação ao familiar também por e-mail ou push.
- Suporte a vários medicamentos e compartimentos.
- Armazenamento persistente das leituras sem rede e reenvio posterior.
- Dashboard publicado na web, com exportação CSV.
- Estatísticas de adesão e detecção de anomalias no histórico.
- Leitura de código do medicamento para conferir a dose.
- Utilizar o servo motor para abrir e fechar a caixa do remédio.
