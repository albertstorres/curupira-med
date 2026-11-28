# Curupira Med • Histórias de usuário

O protótipo acompanha um medicamento. A placa fica presa à caixa, com os componentes voltados para cima quando a caixa está na posição habitual. Os sensores descrevem o ambiente e o manuseio. A confirmação da tomada vem do botão pressionado pelo paciente.

| Sensor ou entrada | História de usuário | Critério de aceitação para a aula |
|---|---|---|
| Potenciômetro | Como paciente, quero pedir ajuda deslizando o controle da caixa para avisar meu cuidador. | Baixar até 20%, subir a pelo menos 90% e manter por um segundo gera um SOS no painel e no Telegram. Para repetir, baixar novamente. |
| Microfone | Como cuidador, quero consultar o nível de ruído perto da caixa para conhecer as condições do ambiente no momento do lembrete. | Observar a amplitude bruta no painel em silêncio e durante alguns segundos de som próximo à placa. O painel mostra a variação sem gravar conversas. |
| Acelerômetro | Como cuidador, quero saber quando a caixa foi movimentada e receber um aviso se ela permanecer inclinada, para poder verificar sua posição. | Um movimento perceptível aparece na linha do tempo. Manter a caixa estável a 60° por pelo menos 5 s gera um aviso no Telegram. Mantê-la nessa posição gera apenas um aviso. Voltar a menos de 30° permite um novo alerta. O estoque permanece igual durante esse teste. |
| Gesto e proximidade | Como paciente, quero aproximar a mão para iniciar a retirada do medicamento sem navegar em menus. | Com a caixa pronta, passar a mão pelo sensor inicia a janela de 20 s. Deixar o prazo expirar aciona o aviso de atraso. |
| Luminosidade | Como cuidador, quero receber um aviso quando a caixa permanecer sob luz intensa para verificar se ficou exposta ao sol. | Com um limite de luz configurado, manter a leitura acima dele por 5 s gera um alerta. A leitura é bruta e indica intensidade luminosa, sem identificar a fonte. |
| Temperatura | Como cuidador, quero acompanhar a temperatura perto da caixa para avaliar as condições de armazenamento. | O painel exibe a temperatura em °C. Quando a média monitorada ultrapassa o limite cadastrado, o cuidador recebe o alerta correspondente. |
| Umidade | Como cuidador, quero consultar a umidade perto da caixa para acompanhar as condições do local. | Com o sensor disponível, o painel exibe a umidade relativa em porcentagem. |
| Botão de confirmação | Como paciente, quero informar que tomei o medicamento para que o cuidador veja o horário e o saldo atualizado. | Durante uma retirada válida, pressionar o botão registra uma confirmação com data e hora e reduz o estoque em uma unidade. |

## Demonstração dos três recursos novos

1. Baixe o controle e depois deslize até o topo por um segundo. Confira o pedido de ajuda no painel e no Telegram.
2. Observe o ruído em silêncio. Produza um som contínuo por dez segundos perto do microfone e acompanhe o painel por duas atualizações.
3. Movimente a caixa e consulte a linha do tempo. Incline-a cerca de 60° por oito segundos, confira o aviso no Telegram e devolva-a à posição habitual.
