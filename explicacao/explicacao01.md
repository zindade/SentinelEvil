# Sentinel32 — Mini SIEM e scanners sem login web

## Acesso

A password da rede Wi-Fi do ESP32 continua ativa. Depois de ligares o computador ou telemóvel à rede `ESP32-Lab`, as páginas web abrem sem uma segunda password:

| Endereço | Conteúdo |
|---|---|
| `http://192.168.4.1/` | Página inicial. |
| `http://192.168.4.1/wifi` | Procura Wi-Fi, resultados e verificação do SSID/BSSID de confiança. |
| `http://192.168.4.1/ble` | Procura e resultados Bluetooth Low Energy. |
| `http://192.168.4.1/siem` | Dashboard Mini SIEM. |
| `http://192.168.4.1/siem/logs` | Eventos e exportação JSON/CSV. |
| `http://192.168.4.1/siem/devices` | Número de dispositivos ligados ao AP. |
| `http://192.168.4.1/siem/sessions` | Informação sobre sessões web; sem login, não são criadas sessões. |
| `http://192.168.4.1/siem/settings` | Configuração do SSID e BSSID de confiança. |

A password `SIEM_PASSWORD` já não é usada e foi removida. A password do access point (`AP_PASSWORD` em `include/secrets.h`) continua a controlar quem consegue ligar-se à rede ESP32.

## Funcionalidades

- Dashboard com dispositivos ligados, estado Wi-Fi, alertas e uptime.
- Scans Wi-Fi e BLE iniciados manualmente.
- Configuração do SSID e BSSID de confiança pelo SIEM Settings.
- Logs em RAM e persistidos como CSV no LittleFS; o ficheiro é limitado a cerca de 16 KB.
- Exportação dos logs através de `/siem/logs?format=json` e `/siem/logs?format=csv`.
- Valores apresentados em HTML são escapados para evitar que um SSID seja interpretado como código HTML.

## Ficheiros do Mini SIEM

| Ficheiro | Responsabilidade |
|---|---|
| `include/log_manager.h`, `src/log_manager.cpp` | Buffer circular e persistência de eventos. |
| `include/device_manager.h`, `src/device_manager.cpp` | Conta estações ligadas através de `WiFi.softAPgetStationNum()`. |
| `src/web_server.cpp` | Páginas públicas, dashboard, validação do BSSID e exportação de logs. |
| `src/main.cpp` | Inicializa armazenamento, Wi-Fi, logs, BLE e servidor HTTP. |

## Compilar e carregar

A partir da pasta do projeto, compila e carrega com:

```bash
PLATFORMIO_CORE_DIR=/tmp/sentinel-pio-core /home/daniel/.platformio/penv/bin/pio run --target upload
```

Depois liga-te à rede `ESP32-Lab` e abre um dos endereços da tabela. No computador do projeto, a compilação é feita com PlatformIO Core no caminho completo porque `pio` não está no `PATH`.

## Limitações

- Sem login web, qualquer dispositivo ligado ao AP pode abrir o dashboard, consultar logs, iniciar scans e alterar a rede de confiança.
- O AP continua protegido pela password Wi-Fi, mas o servidor usa HTTP sem TLS. Não exponhas o dispositivo a uma rede não confiável nem à Internet.
- A contagem de dispositivos mostra apenas um número, não identifica estações.
- A hora dos logs é o uptime desde o arranque, não uma data civil.
- Se LittleFS não montar, os logs ficam apenas em RAM até reiniciar.
