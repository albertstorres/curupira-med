# Curupira Med • Histórias de usuário

O protótipo acompanha um medicamento. A placa fica presa à caixa, com os componentes voltados para cima quando a caixa está na posição habitual. Os sensores descrevem o ambiente e o manuseio. A confirmação da tomada pode ser informada pelo botão ou com duas palmas durante uma retirada aberta.

| Sensor ou entrada | História de usuário | Critério de aceitação para a aula |
|---|---|---|
| Potenciômetro | Como paciente, quero pedir ajuda deslizando o controle da caixa para avisar meu cuidador. | Baixar até 20%, subir a pelo menos 90% e manter por um segundo gera um SOS no painel e no Telegram. Para repetir, baixar novamente. |
| Microfone | Como paciente, quero confirmar a tomada com duas palmas quando for mais fácil que apertar o botão. | Com a retirada aberta, bater duas palmas separadas por cerca de meio segundo registra uma confirmação e desconta uma unidade. A linha do tempo informa o meio utilizado. |
| Acelerômetro | Como cuidador, quero saber quando a caixa foi movimentada e receber um aviso se ela permanecer inclinada, para poder verificar sua posição. | Um movimento perceptível fica registrado no histórico da placa. Manter a caixa estável a 60° por pelo menos 5 s gera um aviso no Telegram. Mantê-la nessa posição gera apenas um aviso. Voltar a menos de 30° permite um novo alerta. O estoque permanece igual durante esse teste. |
| Gesto e proximidade | Como paciente, quero passar a mão da direita para a esquerda para iniciar a retirada do medicamento sem navegar em menus. | Com a caixa pronta, passar a mão da direita para a esquerda sobre o sensor com a caixa apoiada inicia a janela de 20 s. Deixar o prazo expirar aciona o aviso de atraso. |
| Luminosidade | Como cuidador, quero receber um aviso quando a caixa permanecer sob luz intensa para verificar se ficou exposta ao sol. | Com um limite de luz configurado, manter a leitura acima dele por 5 s gera um alerta. A leitura é bruta e indica intensidade luminosa, sem identificar a fonte. |
| Temperatura | Como cuidador, quero acompanhar a temperatura perto da caixa para avaliar as condições de armazenamento. | O painel exibe a temperatura em °C. Quando a média monitorada ultrapassa o limite cadastrado, o cuidador recebe o alerta correspondente. |
| Umidade | Como cuidador, quero consultar a umidade perto da caixa para acompanhar as condições do local. | Com o sensor disponível, o painel exibe a umidade relativa em porcentagem. |
| Botão de confirmação | Como paciente, quero informar que tomei o medicamento para que o cuidador veja o horário e o saldo atualizado. | Durante uma retirada válida, pressionar o botão registra uma confirmação com data e hora e reduz o estoque em uma unidade. |
| Servo da tampa | Como paciente, quero que a caixa abra ao gesto e feche após minha confirmação. | Observar abertura com 1000 µs e fechamento com 1750 µs. Conferir o encaixe na bancada. |
| Buzzer passivo | Como paciente, quero reconhecer pelo som quando a caixa abre, quando o prazo acaba e quando ela fecha. | Um bip ao abrir, tom contínuo após 20 s e dois bipes ao fechar. Durante o atraso, repetir o gesto silencia o alarme e permite confirmar por palmas. O tom sozinho preserva o estoque. |

## Demonstração de SOS, palmas e inclinação

1. Baixe o controle e depois deslize até o topo por um segundo. Confira o pedido de ajuda no painel e no Telegram.
2. Abra uma retirada pelo gesto e bata duas palmas. Confira a confirmação e o saldo na linha do tempo e no cartão de estoque.
3. Movimente a caixa e consulte a linha do tempo. Incline-a cerca de 60° por oito segundos, confira o aviso no Telegram e devolva-a à posição habitual.
