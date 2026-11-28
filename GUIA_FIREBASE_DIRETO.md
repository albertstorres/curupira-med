# Wisdom conectada ao Firebase

O ambiente padrão do PlatformIO é **wisdom_firebase**. O ESP32 usa Wi-Fi e HTTPS para ler e escrever em `alertas/curupira_med/box_01/direto`. A porta USB serve para gravação, alimentação e diagnóstico opcional. Para usar outra fonte USB de energia, mantenha a placa no alcance do Wi-Fi configurado.

- **profile** contém paciente, medicamento, horários, quantidade, mínimo, capacidade e limites ambientais. O painel salva este cadastro com controle de concorrência por ETag e a placa o busca periodicamente.
- **events** guarda ações identificadas pela placa. A confirmação aplica a baixa de estoque com ETag e conserva o ID da última baixa para evitar repetição na retransmissão.
- **device** guarda a última leitura. **telemetry** guarda as amostras históricas com data de recebimento do servidor.
- O servidor web consulta o Firebase e entrega o resultado autenticado ao navegador, inclusive pelo QR code. Execute `tools/iniciar-dashboard.ps1` no Windows. O notebook hospeda o painel e o bot. O envio de dados da placa funciona independentemente desses serviços.

## Configurar outra placa

1. Copie `firmware/curupira_med/config.local.example.h` para `config.local.h` na mesma pasta e configure a rede Wi-Fi de 2,4 GHz.
2. Para operação contínua, habilite o provedor e-mail/senha no Firebase Authentication e crie um usuário exclusivo do dispositivo. Um administrador do projeto deve atribuir a custom claim `curupira_box: box_01` com o Firebase Admin SDK. Preencha FIREBASE_WEB_KEY, FIREBASE_DEVICE_EMAIL e FIREBASE_DEVICE_PASSWORD no arquivo local. O firmware solicita um novo ID token antes da expiração.
3. Compile e grave com `pio run -e wisdom_firebase -t upload`. Aguarde a associação à rede e a sincronização NTP. Confira “Wisdom conectada por Wi-Fi” no painel.
4. Na bancada pode ser provisionada uma credencial temporária de teste com validade explícita. Após o vencimento, é necessário provisionar a identidade permanente ou outra credencial válida. Mantenha credenciais fora do Git.
5. Para voltar ao transporte anterior, grave o ambiente `wisdom`, inicie o registrador serial e rode `tools/iniciar-dashboard.ps1 -Transporte usb`. Use apenas um modo de coleta por vez.

O firmware mantém uma fila limitada em RAM durante interrupções breves. Desligamento ou fila cheia podem perder eventos ainda não publicados. O campo de diagnóstico queueDropped indica descartes por falta de espaço.
