# Curupira Med

Protótipo acadêmico para dispensador de um medicamento. A BlackBoard Wisdom reconhece a abertura pelo gesto da direita para a esquerda e a confirmação pelo botão ou por duas palmas. A Wisdom envia os eventos pelo Wi-Fi diretamente ao Firebase Realtime Database e busca o cadastro no banco. O notebook hospeda o painel do cuidador e o serviço de Telegram.

## Painel do cuidador

Captura da aplicação com dados fictícios para a aula.

![Painel com a última administração, estoque, cuidados com a caixa e linha do tempo](entrega/Painel_Curupira_Med.png)

## Executar e testar

Siga o [roteiro de execução e testes de bancada](entrega/Roteiro_de_testes.md) para compilar no PlatformIO, iniciar o painel e validar as funcionalidades. O [guia do Firebase direto](GUIA_FIREBASE_DIRETO.md) detalha as credenciais e os caminhos do banco.

## Demonstração

1. Cadastre o paciente e o medicamento e disponibilize uma unidade para o teste.
2. Com a placa apoiada, passe a mão da direita para a esquerda. Quando o visor indicar abertura, pressione o botão ou bata duas palmas com cerca de meio segundo de intervalo.
3. Confira o meio de confirmação na linha do tempo e a baixa de uma unidade no cartão de estoque. Após 20 segundos sem confirmação, a bancada sinaliza atraso.
4. Para demonstrar o SOS, baixe o potenciômetro até 20% ou menos, suba até pelo menos 90% e mantenha por um segundo. Para usar o bot, configure CURUPIRA_TELEGRAM_TOKEN e CURUPIRA_TELEGRAM_CHAT no ambiente e execute python tools/telegram_wisdom.py.

O navegador consulta o serviço local a cada meio segundo. O servidor lê o estado e os eventos publicados pela placa no Firebase. O painel mostra temperatura, umidade, exposição à luz intensa e inclinação, além das administrações por dia e dos filtros de medicação e alertas.

## Documentos

- [História do usuário e arquitetura](entrega/Curupira_Med_Case.pdf)
- [Roteiro da apresentação](entrega/Curupira_Med_Final_Roteiro.pdf)

[Histórias dos sensores e do SOS manual](entrega/Historias_dos_sensores.txt)
