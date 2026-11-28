# Curupira Med

Protótipo acadêmico para dispensador de um medicamento. A BlackBoard Wisdom reconhece a abertura pelo gesto da direita para a esquerda e a confirmação pelo botão ou por duas palmas. O notebook recebe os eventos pela USB e alimenta o painel local e a integração com o Firebase Realtime Database.

## Painel do cuidador

Captura da aplicação com dados fictícios para a aula.

![Painel com a última administração, estoque, cuidados com a caixa e linha do tempo](entrega/Painel_Curupira_Med.png)

## Executar no Windows

1. Abra a pasta no PlatformIO e compile o ambiente wisdom. Conecte a Wisdom e envie o firmware com Upload.
2. Crie a pasta data. Instale as dependências com `python -m pip install pyserial qrcode==8.2`. Em seguida, execute python tools/registrar_wisdom.py. A configuração de bancada usa COM5 e 115200 baud.
3. Em outro terminal, execute python tools/dashboard_usb.py e abra http://127.0.0.1:8765/. Cadastre dados fictícios para a demonstração.
4. Para sincronizar com seu próprio Firebase, ajuste o endereço cloud_base no servidor, proteja o nó do dispositivo contra leitura e escrita públicas e forneça a credencial autorizada pela variável de ambiente CURUPIRA_RTDB_TOKEN no processo servidor. Use uma identidade restrita ao dispositivo. O painel também funciona localmente.

Para consultar pelo celular, abra **Abrir no celular** no painel do notebook e escaneie o QR na mesma rede Wi-Fi. A porta TCP 8766 deve estar acessível na rede local. O link é de consulta e muda quando o servidor reinicia.

## Demonstração

1. Cadastre o paciente e o medicamento e disponibilize uma unidade para o teste.
2. Com a placa apoiada, passe a mão da direita para a esquerda. Quando o visor indicar abertura, pressione o botão ou bata duas palmas com cerca de meio segundo de intervalo.
3. Confira o meio de confirmação na linha do tempo e a baixa de uma unidade no cartão de estoque. Após 20 segundos sem confirmação, a bancada sinaliza atraso.
4. Para demonstrar o SOS, baixe o potenciômetro até 20% ou menos, suba até pelo menos 90% e mantenha por um segundo. Para usar o bot, configure CURUPIRA_TELEGRAM_TOKEN e CURUPIRA_TELEGRAM_CHAT no ambiente e execute python tools/telegram_wisdom.py.

O navegador consulta o serviço local a cada meio segundo. O histórico e o estado da caixa são sincronizados com o Firebase em segundo plano. O painel mostra temperatura, umidade, exposição à luz intensa e inclinação, além das administrações por dia e dos filtros de medicação e alertas.

## Documentos

- [História do usuário e arquitetura](entrega/Curupira_Med_Case.pdf)
- [Roteiro da apresentação](entrega/Curupira_Med_Final_Roteiro.pdf)

[Histórias dos sensores e do SOS manual](entrega/Historias_dos_sensores.txt)
