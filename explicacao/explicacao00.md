# Explicação do projeto Sentinel32

## O que é

O Sentinel32 é um monitor sem fios feito para uma placa ESP32, com PlatformIO e Arduino. A placa cria uma rede Wi-Fi própria, mostra um painel web local, permite procurar redes Wi-Fi e dispositivos Bluetooth Low Energy (BLE), e compara uma rede escolhida com uma configuração de confiança.

É um projeto de aprendizagem e monitorização defensiva. Um resultado suspeito significa que foi observada uma diferença em relação à configuração guardada; não prova, por si só, que exista um ataque.

## O que o projeto faz atualmente

- Cria um ponto de acesso Wi-Fi chamado `ESP32-Lab`.
- Inicia um servidor HTTP na porta 80. O painel fica normalmente em `http://192.168.4.1`.
- Permite iniciar manualmente uma procura de redes Wi-Fi pelo painel. Guarda temporariamente os resultados com SSID, BSSID, intensidade do sinal (RSSI), canal, tipo de segurança e estado.
- Permite guardar SSID e BSSID de uma rede de confiança. Estes dois valores ficam na memória NVS do ESP32 e mantêm-se após reiniciar.
- Compara as redes encontradas com a rede de confiança e calcula um indicador de risco entre 0 e 100.
- Permite iniciar manualmente uma procura BLE ativa de cinco segundos. Mostra endereço, RSSI e o tempo de funcionamento do ESP32 quando o dispositivo foi visto.
- Mantém os resultados em memória até uma nova procura ou reinício. Não há histórico persistente de eventos nem procura automática periódica.

### Como funciona a comparação Wi-Fi

- SSID e BSSID correspondentes à configuração guardada: `TRUSTED` na tabela e estado global `NORMAL`.
- SSID correspondente e BSSID diferente: `UNKNOWN BSSID`, estado global `SUSPICIOUS` e mais 50 pontos por observação, até ao máximo de 100.
- Rede de confiança não encontrada: `TRUSTED NETWORK NOT FOUND` e mais 10 pontos.
- Redes com outro SSID contam como desconhecidas, mas não aumentam o risco atual.
- A comparação de BSSID ignora maiúsculas e minúsculas.

Uma rede com o mesmo SSID e outro BSSID pode ser legítima, por exemplo, por causa de um sistema mesh, extensor, outro ponto de acesso ou troca de router. Investiga o contexto antes de tirar conclusões.

## Estrutura dos ficheiros

| Caminho | Função |
|---|---|
| `platformio.ini` | Define o ambiente `esp32dev`, a plataforma Espressif 32, o Arduino, a velocidade do monitor série e a dependência NimBLE-Arduino. |
| `src/main.cpp` | Inicializa o monitor série e os módulos; no ciclo principal, atende pedidos HTTP. |
| `src/wifi_manager.cpp` | Configura o ESP32 em modo de ponto de acesso e estação e executa a procura Wi-Fi. |
| `src/ble_scanner.cpp` | Inicializa NimBLE e executa a procura BLE ativa. |
| `src/security_engine.cpp` | Compara os resultados Wi-Fi com SSID/BSSID de confiança, define o estado e calcula o risco. |
| `src/storage.cpp` | Guarda, lê e remove SSID/BSSID na NVS através de `Preferences`. |
| `src/web_server.cpp` | Gera o painel HTML, recebe as ações do utilizador e mostra resultados. |
| `include/config.h` | Define valores gerais como o SSID do ponto de acesso, porta HTTP, duração da procura BLE e limites do risco. |
| `include/wifi_manager.h` | Declara a estrutura e as funções relacionadas com redes Wi-Fi. |
| `include/ble_scanner.h` | Declara a estrutura e as funções relacionadas com dispositivos BLE. |
| `include/security_engine.h` | Declara o resultado da análise e a função de comparação. |
| `include/storage.h` | Declara as funções de armazenamento da rede de confiança. |
| `include/web_server.h` | Declara as funções de inicialização e atendimento do servidor web. |
| `include/secrets.example.h` | Modelo local da configuração da palavra-passe do ponto de acesso. |
| `include/secrets.h` | Configuração local incluída pelo código. Deve existir para compilar e está excluída do Git. Não partilhes nem publiques a palavra-passe. |
| `.pio/` | Ficheiros gerados pelo PlatformIO durante a compilação, incluindo o firmware. |
| `test/`, `lib/` | Pastas convencionais do PlatformIO; atualmente contêm apenas ficheiros README. |
| `.vscode/` | Configuração local para o Visual Studio Code. |

## Rotas do painel

| Rota | Método | Função |
|---|---|---|
| `/` | GET | Mostra o painel e os resultados disponíveis. |
| `/save` | POST | Guarda os campos `ssid` e `bssid` da rede de confiança. |
| `/scanwifi` | GET | Executa uma procura Wi-Fi e regressa ao painel. |
| `/scanble` | GET | Executa uma procura BLE e regressa ao painel. |

## Como compilar

### Pré-requisitos

- PlatformIO Core ou a extensão PlatformIO instalada no Visual Studio Code.
- Ambiente da placa ESP32 compatível com `esp32dev`.
- Para carregar o firmware, uma placa ligada ao computador por USB e o respetivo controlador USB-série, se necessário.

### Configurar a palavra-passe

O código inclui `include/secrets.h`, que não deve ir para o Git. Se ainda não existir, cria-o a partir do modelo:

```bash
cp include/secrets.example.h include/secrets.h
```

Edita `include/secrets.h` e define uma palavra-passe própria, com pelo menos oito caracteres. Não publiques essa palavra-passe. O ficheiro de modelo pode conter um valor de exemplo; substitui-o por uma palavra-passe adequada antes de usar o ponto de acesso.

### Comandos principais

Executa os comandos a partir da pasta principal do projeto, onde está `platformio.ini`:

```bash
pio run
```

Este comando compila o projeto. O ficheiro gerado fica em:

```text
.pio/build/esp32dev/firmware.bin
```

Para compilar e carregar o programa para a placa:

```bash
pio run --target upload
```

Para abrir o monitor série a 115200 baud:

```bash
pio device monitor
```

Para listar portas série disponíveis:

```bash
pio device list
```

Se houver mais de uma porta ou a deteção automática falhar, indica a porta explicitamente, ajustando o nome ao teu sistema:

```bash
pio run --target upload --upload-port /dev/ttyUSB0
```

No Windows, a porta pode ter um nome como `COM3`; no macOS, pode começar por `/dev/cu.`.

### Comando disponível neste computador

Neste ambiente, o executável `pio` não está no `PATH` e a pasta normal do PlatformIO é só de leitura. O build foi compilado com sucesso usando o estado temporário em `/tmp`:

```bash
PLATFORMIO_CORE_DIR=/tmp/sentinel-pio-core /home/daniel/.platformio/penv/bin/pio run
```

Para carregar para uma placa neste mesmo ambiente:

```bash
PLATFORMIO_CORE_DIR=/tmp/sentinel-pio-core /home/daniel/.platformio/penv/bin/pio run --target upload
```

Estes caminhos são específicos deste computador. Noutro computador, usa normalmente `pio run` e `pio run --target upload`, com o PlatformIO instalado e disponível no terminal.

## Como usar depois de carregar

1. Liga a placa ESP32 por USB e carrega o firmware.
2. No monitor série a 115200 baud, confirma que o ponto de acesso iniciou e consulta o IP mostrado.
3. Liga o telemóvel ou computador à rede `ESP32-Lab` usando a palavra-passe configurada.
4. Abre `http://192.168.4.1` no navegador. Usa HTTP, não HTTPS.
5. Guarda o SSID e BSSID da rede que queres tratar como referência.
6. Usa **Scan Wi-Fi** ou **Scan BLE** para iniciar cada procura.

O ponto de acesso não fornece acesso à Internet. O painel usa HTTP local e não foi concebido para ser exposto à Internet.

## Dez ideias para desenvolver a parte de Wi-Fi

1. **Mostrar o tipo de segurança de cada rede** — apresentar se a rede é aberta ou protegida e, se a API da placa permitir, distinguir WPA2/WPA3. O código já recolhe um campo `security`, mas a tabela atual não o mostra.
2. **Adicionar uma vista de canais** — agrupar redes por canal e mostrar quantas redes existem em cada canal para ajudar a perceber congestionamento.
3. **Guardar várias redes de confiança** — suportar vários BSSIDs legítimos para redes mesh, routers com várias bandas ou pontos de acesso da mesma organização.
4. **Melhorar a validação do formulário** — verificar SSID e formato do BSSID antes de guardar e mostrar uma mensagem clara se os valores forem inválidos.
5. **Mostrar a evolução do RSSI** — guardar amostras durante uma sessão e desenhar um gráfico simples da intensidade do sinal da rede escolhida.
6. **Adicionar filtros e ordenação** — permitir ordenar por RSSI, canal, SSID ou estado e filtrar redes abertas, desconhecidas ou de confiança.
7. **Registar eventos de análise** — manter uma lista com hora, SSID, BSSID, RSSI e motivo do alerta; começar por memória e, se necessário, persistir na NVS ou noutro armazenamento.
8. **Explicar cada alerta no painel** — mostrar qual observação ativou o risco, quantos pontos acrescentou e quando a procura foi feita.
9. **Adicionar procura periódica configurável** — permitir ativar/desativar intervalos de procura e escolher a frequência, cuidando do consumo de energia e da capacidade do servidor de responder.
10. **Exportar resultados para análise local** — disponibilizar uma descarga CSV ou JSON dos resultados e eventos, com opção para remover SSIDs/BSSIDs antes de partilhar.

## Limitações e cuidados

- O painel atual é HTTP e não tem autenticação. Mantém o acesso limitado à rede local do ESP32.
- O estado de segurança é uma comparação simples com um SSID e BSSID; não confirma intrusões.
- O endereço BLE pode ser aleatório e não deve ser interpretado como identificador permanente de uma pessoa ou equipamento.
- Faz procuras apenas em redes e ambientes onde tens autorização para monitorizar.
