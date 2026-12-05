# 2WD Robot Control

Projeto para testar técnicas de controle de motores DC em um robô de duas rodas (2WD), usando ESP32, ponte H dupla L298N e encoders ópticos.

## Objetivos

1. **Deslocamento por distância**: fazer o robô percorrer uma distância definida com precisão, usando a realimentação dos encoders.
2. **Partida e parada suaves**: usar técnicas de controle para evitar trancos na aceleração e na frenagem.

## Hardware

| Componente | Quantidade | Função |
|---|---|---|
| Módulo ESP32 com bateria 18650 e carregador embutidos | 1 | Microcontrolador: lê os encoders, roda o controle e gera o PWM |
| Ponte H dupla L298N | 1 | Driver de potência dos dois motores |
| Motor DC 5 V com caixa de redução | 2 | Tração das rodas esquerda e direita |
| Encoder óptico com disco de 20 furos | 2 | Mede a rotação de cada roda |

### Pinagem

| Sinal | GPIO do ESP32 |
|---|---|
| Encoder direito | 18 |
| Encoder esquerdo | 19 |
| L298N IN1 (motor esquerdo) | 27 |
| L298N IN2 (motor esquerdo) | 26 |
| L298N IN3 (motor direito) | 25 |
| L298N IN4 (motor direito) | 33 |

IN1/IN2 controlam o motor esquerdo (OUT1/OUT2), e IN3/IN4 o motor direito (OUT3/OUT4). Como ENA e ENB não estão ligados ao ESP32, eles ficam com os jumpers da placa (sempre habilitados), e o PWM é aplicado diretamente nos pinos IN.

### Resolução dos encoders

Cada disco tem 20 furos. O firmware conta as bordas de subida e de descida, o que dá **40 contagens por volta**. A distância por contagem é:

```
distância_por_contagem = (π × diâmetro_da_roda) / 40
```

Com uma roda de 65 mm, cada contagem equivale a cerca de 5,1 mm. Meça a sua roda e ajuste `WHEEL_DIAMETER_MM` em `config.h`.

## Técnicas de controle

Cada roda tem um controlador em cascata, alimentado por um perfil de movimento:

```
perfil de movimento ──► posRef, velRef
                              │
velCmd = velRef + kpos·(posRef − pos) + ksync·(correção de sincronismo)
pwm    = zona_morta + kff·|velCmd|  +  PID(velCmd − vel)
         └──── feedforward ─────┘     └─ realimentação ─┘
```

- **Perfil de velocidade**: gera a cada instante a posição e a velocidade de referência, respeitando a velocidade e a aceleração máximas. É o que suaviza a partida e a parada. Três formatos, para comparar:
  - `0` **degrau**: velocidade máxima desde o início, sem suavização (referência para comparação);
  - `1` **trapézio**: aceleração constante na partida e na parada;
  - `2` **curva em S**: aceleração senoidal, que começa e termina em zero, sem trancos.

  Se a distância for curta demais para atingir a velocidade máxima, o pico é reduzido automaticamente.
- **Malha de posição** (`kpos`): corrige o atraso ou o avanço de cada roda em relação à posição de referência. Garante que a distância final seja a pedida.
- **PID de velocidade** (`kp`, `ki`, `kd`): faz a velocidade medida seguir a comandada. Tem anti-windup para o integrador não acumular quando o PWM satura.
- **Feedforward** (`kff`, `dz`): estima o PWM necessário para cada velocidade, incluindo a zona morta do motor (o PWM mínimo para ele vencer o atrito). Assim o PID só corrige o que falta. O comando `cal` mede esses valores.
- **Sincronismo** (`ksync`): se uma roda se adianta à outra, ela desacelera e a outra acelera, mantendo o robô em linha reta.
- **Acomodação**: quando o perfil termina, o controle continua até as duas rodas chegarem ao alvo (tolerância `tol`) ou até 1,5 s se passarem. Depois, os motores são freados.

### Medição de velocidade

Com só 20 furos, contar pulsos em janelas de 10 ms daria 0 ou 1 pulso por janela. Em vez disso, o firmware mede o **tempo entre duas bordas de subida**, que dá uma leitura de velocidade a cada furo. Depois aplica um filtro passa-baixa.

### Sentido de giro

O encoder de um canal só não detecta o sentido. O firmware usa o sentido comandado e **nunca inverte o motor no meio de um deslocamento**: se uma roda passar do alvo, ela freia em vez de voltar. Assim a contagem não se perde.

## Software

### Estrutura

```
robot_control/
├── robot_control.ino   setup() e loop()
├── config.h            pinos, medidas mecânicas e valores padrão
├── Encoder.h/.cpp      leitura dos encoders por interrupção e medição de velocidade
├── Motor.h/.cpp        PWM nos pinos da L298N (frente, ré, freio, livre)
├── Pid.h/.cpp          PID com feedforward e anti-windup
├── MotionProfile.h/.cpp perfis degrau, trapézio e curva em S
├── Wheel.h/.cpp        controle em cascata de uma roda
├── Robot.h/.cpp        máquina de estados, sincronismo, calibração e telemetria
├── Params.h/.cpp       parâmetros ajustáveis, salvos na flash (NVS)
└── Commands.h/.cpp     comandos pela serial
```

### Instalação (Arduino IDE)

1. Em **Arquivo → Preferências → URLs adicionais**, adicione `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
2. Em **Gerenciador de placas**, instale **esp32** da Espressif (versão 2.x, 3.x ou 4.x).
3. Abra `robot_control/robot_control.ino`. Os outros arquivos aparecem como abas.
4. Selecione a placa **ESP32 Dev Module** e a porta, e carregue.
5. Abra o **Monitor Serial** a **115200 baud**, com fim de linha **Nova linha**, e digite `h`.

Não é preciso instalar nenhuma biblioteca extra.

### Comandos

Distâncias em cm e velocidades em cm/s.

| Comando | Função |
|---|---|
| `f <cm>` / `r <cm>` | Anda para frente / de ré a distância dada |
| `s` | Para (freia) |
| `perfil <0\|1\|2>` | Degrau, trapézio ou curva em S |
| `v <cm/s>` | Velocidade máxima |
| `a <cm/s²>` | Aceleração máxima |
| `kp`, `ki`, `kd <valor>` | Ganhos do PID de velocidade |
| `kpos <valor>` | Ganho da malha de posição |
| `ksync <valor>` | Ganho do sincronismo |
| `kff <esq> [dir]` | Feedforward (PWM por mm/s) |
| `dz <esq> [dir]` | Zona morta (PWM mínimo) |
| `tol <mm>` | Tolerância de chegada |
| `pwm <esq> [dir]` | Malha aberta, de -1023 a 1023 |
| `cal` | Calibra `kff` e `dz` (com o robô suspenso) |
| `st` | Estado, posição, velocidade e PWM das rodas |
| `zero` | Zera os encoders |
| `log <0..4>` | Telemetria: 0 desliga, 1 posição, 2 velocidade, 3 PWM, 4 CSV |
| `cfg` | Mostra os parâmetros |
| `save` / `load` / `default` | Salva na flash, carrega da flash, volta ao padrão |

### Primeiros passos

1. **Sentido dos motores**: com o robô suspenso, envie `pwm 600`. As duas rodas devem girar para frente. Se uma girar ao contrário, inverta `LEFT_MOTOR_INVERTED` ou `RIGHT_MOTOR_INVERTED` em `config.h` (ou troque os fios do motor). Pare com `s`.
2. **Encoders**: gire cada roda com a mão e confira com `st` se a posição muda. Uma volta deve dar cerca de 20,4 cm (com roda de 65 mm).
3. **Calibração**: ainda suspenso, envie `cal`. O robô aplica degraus de PWM, mede a velocidade das rodas e calcula `kff` e `dz` para cada uma. Depois envie `save`.
4. **Primeiro deslocamento**: no chão, envie `f 50`. Ao final, aparece a distância percorrida por cada roda e o erro.
5. **Comparação dos perfis**: envie `log 2` e abra o **Serial Plotter**. Repita `f 100` com `perfil 0`, `perfil 1` e `perfil 2` para ver a diferença na partida e na parada. Com `log 1` aparecem as posições.
6. **Ajuste fino**: se a velocidade oscilar, reduza `kp` ou `ki`. Se a roda demorar a seguir a referência, aumente-os. Se o robô puxar para um lado, aumente `ksync`. Salve com `save`.

Para analisar os dados numa planilha ou em Python, use `log 4`: o firmware imprime um CSV com tempo, referências, posições, velocidades e PWM.

## Observações

- A L298N tem uma queda de tensão de cerca de 2 V. Para que os motores recebam algo próximo de 5 V, a alimentação da ponte precisa ser maior que isso. Uma única 18650 (3,7 a 4,2 V) alimentando a ponte deixaria só uns 2 V nos motores, o que pode não bastar para tirá-los da inércia.
- Evite o GPIO 12 para os encoders: é um pino de *strapping* do ESP32 e, em nível alto durante o boot, faz a flash ser alimentada com 1,8 V e o ESP32 não inicia nem aceita gravação. Por isso os encoders usam os GPIOs 18 e 19.
- O ESP32 trabalha com 3,3 V. Verifique se o sinal de saída dos encoders é compatível antes de ligá-lo direto nos GPIOs.
- Com a ponte H alimentada abaixo do ideal, a velocidade máxima cai. Se o PWM saturar em 1023 durante o cruzeiro (veja com `log 3`), reduza a velocidade com `v`.
