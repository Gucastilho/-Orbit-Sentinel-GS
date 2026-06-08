# 🛰️ Orbit Sentinel

> **Observando hoje para proteger o amanhã**

Plataforma acadêmica de monitoramento climático em tempo real baseada em IoT, desenvolvida com ESP32, HiveMQ Cloud e Node-RED. O sistema coleta dados de temperatura, umidade e fumaça, processa alertas visuais e sonoros localmente no hardware e transmite as leituras via MQTT para um dashboard de monitoramento.

---

## 📋 Índice

- [Visão Geral](#visão-geral)
- [Arquitetura](#arquitetura)
- [Tecnologias](#tecnologias)
- [Hardware Simulado](#hardware-simulado)
- [Regras de Negócio](#regras-de-negócio)
- [Estrutura do Repositório](#estrutura-do-repositório)
- [Como Executar](#como-executar)
- [Configuração Node-RED](#configuração-node-red)
- [Tópicos MQTT](#tópicos-mqtt)
- [Demonstração dos Cenários](#demonstração-dos-cenários)
- [Integrantes](#integrantes)

---

## Visão Geral

O **Orbit Sentinel** monitora continuamente condições ambientais e emite alertas preventivos para auxiliar na identificação antecipada de riscos como enchentes, queimadas e ondas de calor.

O sistema opera em três níveis de alerta:

| Nível | Cor | Indicação |
|-------|-----|-----------|
| 🟢 SEGURO | LED Verde | Condições normais |
| 🟡 ATENÇÃO | LED Amarelo | Condições em observação |
| 🔴 PERIGO | LED Vermelho + Buzzer | Ação imediata necessária |

---

## Arquitetura

```
┌─────────────────────────┐
│   Wokwi — ESP32         │
│   DHT22 · MQ-2          │
│   LEDs · Buzzer         │
└────────────┬────────────┘
             │ MQTT/TLS
             │ porta 8883
             ▼
┌─────────────────────────┐
│   HiveMQ Cloud          │
│   Broker MQTT           │
└────────────┬────────────┘
             │ Subscribe
             ▼
┌─────────────────────────┐
│   Node-RED              │
│   Processamento         │
│   Dashboard /ui         │
└─────────────────────────┘
```

---

## Tecnologias

| Camada | Tecnologia |
|--------|-----------|
| Simulação | [Wokwi](https://wokwi.com) + ESP32 DevKit V1 |
| Firmware | Arduino Framework (C++) |
| Comunicação | MQTT/TLS via [HiveMQ Cloud](https://www.hivemq.com/mqtt-cloud-broker/) |
| Processamento | [Node-RED](https://nodered.org) |
| Dashboard | Node-RED Dashboard (`http://localhost:1880/ui`) |
| Contexto | FIWARE Orion Context Broker (NGSIv2) |

---

## Hardware Simulado

| Componente | Tipo | GPIO |
|-----------|------|------|
| ESP32 DevKit V1 | Microcontrolador | — |
| DHT22 | Temperatura e Umidade | GPIO 4 |
| Potenciômetro | Simula sensor MQ-2 (fumaça) | GPIO 34 |
| LED Verde | Alerta visual — Seguro | GPIO 25 |
| LED Amarelo | Alerta visual — Atenção | GPIO 26 |
| LED Vermelho | Alerta visual — Perigo | GPIO 27 |
| Buzzer | Alerta sonoro — Perigo | GPIO 14 |

> O sensor MQ-2 é simulado por um potenciômetro no Wokwi. Girar o knob no sentido horário aumenta o valor ADC, simulando maior concentração de fumaça.

---

## Regras de Negócio

### Temperatura

| Condição | Faixa | Nível |
|----------|-------|-------|
| Normal | < 30°C | 🟢 SEGURO |
| Atenção | 30°C – 39°C | 🟡 ATENÇÃO |
| Perigo | ≥ 40°C | 🔴 PERIGO |

### Umidade

| Condição | Faixa | Nível |
|----------|-------|-------|
| Normal | ≥ 40% | 🟢 SEGURO |
| Atenção | 20% – 39% | 🟡 ATENÇÃO |
| Perigo | < 20% | 🔴 PERIGO |

### Fumaça (ADC 0 – 4095)

| Condição | Faixa | Nível |
|----------|-------|-------|
| Normal | ≤ 300 ADC | 🟢 SEGURO |
| Atenção | 301 – 700 ADC | 🟡 ATENÇÃO |
| Perigo | > 700 ADC | 🔴 PERIGO |

> O nível geral do sistema é sempre o **mais crítico** entre os três sensores.

---

## Estrutura do Repositório

```
orbit-sentinel/
├── esp32/
│   ├── firmware.ino          # Código final do ESP32 (v5.0)
│   └── diagram.json          # Circuito Wokwi
├── nodered/
│   └── flows.json            # Fluxos Node-RED exportados
├── fiware/
│   ├── docker-compose.yml    # Stack FIWARE (Orion + IoT Agent + MongoDB)
│   └── provision_fiware.sh   # Script de provisionamento automático
├── docs/
│   ├── documentacao_tecnica.md
│   ├── instalacao.md
│   └── apresentacao.md
└── README.md
```

---

## Como Executar

### Pré-requisitos

- Conta no [Wokwi](https://wokwi.com)
- Conta no [HiveMQ Cloud](https://www.hivemq.com/mqtt-cloud-broker/) (plano gratuito)
- [Node-RED](https://nodered.org) instalado localmente ou via Docker

### 1. Configurar o HiveMQ Cloud

1. Crie um cluster gratuito no HiveMQ Cloud
2. Em **Access Management**, crie um usuário e senha
3. Anote o **URL do cluster**, **usuário** e **senha**

### 2. Configurar o Wokwi

1. Acesse `https://wokwi.com/projects/new/esp32`
2. Cole o conteúdo de `esp32/firmware.ino` no arquivo `sketch.ino`
3. Cole o conteúdo de `esp32/diagram.json` no arquivo `diagram.json`
4. No `sketch.ino`, preencha suas credenciais:

```cpp
const char* MQTT_BROKER = "SEU-CLUSTER.s1.eu.hivemq.cloud";
const char* MQTT_USER   = "seu_usuario";
const char* MQTT_PASS_  = "sua_senha";
```

5. Clique em **▶ Play**

### 3. Configurar o Node-RED

1. Acesse `http://localhost:1880`
2. Importe o arquivo `nodered/flows.json` via **Menu → Import**
3. Configure o broker MQTT (ver seção abaixo)
4. Clique em **Deploy**
5. Acesse o dashboard em `http://localhost:1880/ui`

---

## Configuração Node-RED

Configure o nó **mqtt-broker** com os seguintes parâmetros:

| Campo | Valor |
|-------|-------|
| Servidor | `SEU-CLUSTER.s1.eu.hivemq.cloud` |
| Porta | `8883` |
| Protocolo | `MQTT V4 (3.1.1)` |
| TLS | Ativado (sem certificado customizado) |
| Usuário | seu usuário HiveMQ |
| Senha | sua senha HiveMQ |

> ⚠️ Use obrigatoriamente a porta **8883** (TCP/TLS) e protocolo **MQTT V4**. A porta 8884 é WebSocket e não é compatível com o nó mqtt do Node-RED.

---

## Tópicos MQTT

| Tópico | Conteúdo |
|--------|---------|
| `orbit-sentinel/status` | Leitura consolidada de todos os sensores |

### Exemplo de payload publicado

```json
{
  "temperatura": 25,
  "umidade": 60,
  "fumaca": 150,
  "nivel": "SEGURO",
  "device_id": "orbit-esp32-v5",
  "ts": 12500
}
```

---

## Demonstração dos Cenários

Para demonstrar os três níveis de alerta durante a simulação no Wokwi:

### 🟢 Cenário Normal
- DHT22: temperatura `25°C`, umidade `60%`
- Potenciômetro (MQ-2): posição mínima (~0 ADC)
- Resultado: LED Verde aceso

### 🟡 Cenário Atenção
- DHT22: temperatura `34°C` ou umidade `30%`
- Potenciômetro: posição média (~450 ADC)
- Resultado: LED Amarelo aceso

### 🔴 Cenário Perigo
- DHT22: temperatura `45°C` ou umidade `15%`
- Potenciômetro: posição máxima (~900 ADC)
- Resultado: LED Vermelho aceso + Buzzer acionado

## 👥 Participantes
| Nome                           | RM       |
| ------------------------------ | -------- |
| **Eduarda da Silva Brito**     | RM567347 |
| **Gustavo Castilho Gonçalves** | RM566970 |
| **Gustavo Moretim Canzi**      | RM567683 |
| **Lucca Ghiraldi Urso**        | RM556739 |
