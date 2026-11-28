# Curupira Med

Protótipo acadêmico para um medicamento. A BlackBoard Wisdom registra a abertura por gesto e a confirmação pelo botão. O notebook recebe os eventos pela USB e alimenta o painel local e a integração com o Firebase Realtime Database.

## Executar no Windows

1. Abra a pasta no PlatformIO e compile o ambiente wisdom. Conecte a Wisdom e envie o firmware com Upload.
2. Crie a pasta data. Com Python e pyserial instalados, execute python tools/registrar_wisdom.py. A configuração de bancada usa COM5 e 115200 baud.
3. Em outro terminal, execute python tools/dashboard_usb.py e abra http://127.0.0.1:8765/. Cadastre dados fictícios para a demonstração.
4. Para sincronizar com seu próprio Firebase, ajuste o endereço cloud_base no servidor, proteja o nó do dispositivo contra leitura e escrita públicas e forneça a credencial autorizada pela variável de ambiente CURUPIRA_RTDB_TOKEN no processo servidor. Use uma identidade restrita ao dispositivo. O painel também funciona localmente.

## Documentos

- [História do usuário e arquitetura](entrega/Curupira_Med_Case.pdf)
- [Roteiro da apresentação](entrega/Curupira_Med_Final_Roteiro.pdf)

[Histórias dos sensores e do SOS manual](entrega/Historias_dos_sensores.txt)
