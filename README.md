# 2WD Robot Control

Projeto para testar técnicas de controle de motores DC em um robô de duas rodas (2WD), usando ESP32, ponte H dupla MX1508 e encoders ópticos.

## Objetivos

1. **Deslocamento por distância**: fazer o robô percorrer uma distância definida com precisão, usando a realimentação dos encoders.
2. **Giro no próprio eixo**: girar o robô um ângulo definido, com as rodas em sentidos opostos.
3. **Partida e parada suaves**: usar técnicas de controle para evitar trancos na aceleração e na frenagem.

## Hardware

| Componente | Quantidade | Função |
|---|---|---|
| Módulo ESP32 com bateria 18650 e carregador embutidos | 1 | Microcontrolador: lê os encoders, roda o controle e gera o PWM |
| Ponte H dupla MX1508 (vendida como "mini L298N") | 1 | Driver de potência dos dois motores |
| Motor DC 5 V com caixa de redução | 2 | Tração das rodas esquerda e direita |
| Encoder óptico com disco de 20 furos | 2 | Mede a rotação de cada roda |

### Pinagem

| Sinal | GPIO do ESP32 |
|---|---|
| Encoder direito | 18 |
| Encoder esquerdo | 19 |
| MX1508 IN1 (motor esquerdo) | 27 |
| MX1508 IN2 (motor esquerdo) | 26 |
| MX1508 IN3 (motor direito) | 25 |
| MX1508 IN4 (motor direito) | 33 |

IN1/IN2 controlam o motor esquerdo (saída do motor A), e IN3/IN4 o motor direito (saída do motor B). A MX1508 não tem pinos de habilitação: o PWM é aplicado diretamente nos pinos IN.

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
pwm    = curva_calibrada(|velCmd|)  +  PID(velCmd − vel)
         └──── feedforward ─────┘     └─ realimentação ─┘
```

- **Perfil de velocidade**: gera a cada instante a posição e a velocidade de referência, respeitando a velocidade e a aceleração máximas. É o que suaviza a partida e a parada. Três formatos, para comparar:
  - `0` **degrau**: velocidade máxima desde o início, sem suavização (referência para comparação);
  - `1` **trapézio**: aceleração constante na partida e na parada;
  - `2` **curva em S** (padrão): aceleração senoidal, que começa e termina em zero, sem trancos.

  Se a distância for curta demais para atingir a velocidade máxima, o pico é reduzido automaticamente.
- **Malha de posição** (`kpos`): corrige o atraso ou o avanço de cada roda em relação à posição de referência. Garante que a distância final seja a pedida.
- **PID de velocidade** (`kp`, `ki`, `kd`): faz a velocidade medida seguir a comandada. Tem anti-windup para o integrador não acumular quando o PWM satura.
- **Feedforward**: estima o PWM necessário para cada velocidade, e o PID só corrige o que falta. A relação entre PWM e velocidade não é uma reta: o motor só parte acima de um certo PWM e, depois, a velocidade cresce cada vez menos. Por isso o comando `cal` mede a curva real de cada roda e guarda uma tabela, que o firmware interpola. Antes de calibrar, vale a reta `dz + kff·v`.
- **Compensação do atrito de partida**: tirar a roda do repouso exige mais PWM do que mantê-la girando. Enquanto o encoder não registra movimento, o feedforward é elevado ao PWM de partida medido na calibração.
- **Sincronismo** (`ksync`): se uma roda se adianta à outra, ela desacelera e a outra acelera, mantendo o robô em linha reta.
- **Acomodação**: quando o perfil termina, o controle continua até as duas rodas chegarem ao alvo (tolerância `tol`) ou até 1,5 s se passarem. Depois, os motores são freados.

### Giro no próprio eixo

No giro, as rodas andam em sentidos opostos e o robô gira em torno do ponto médio entre elas. Cada roda percorre um arco:

```
arco = ângulo (rad) × bitola / 2
```

A bitola é a distância entre os centros das bandas de rodagem das duas rodas. Com bitola de 130 mm, um giro de 90° dá um arco de 10,2 cm por roda. O giro usa o mesmo controle do deslocamento em linha reta (perfil, malha de posição, PID e sincronismo); o sincronismo, aqui, mantém o centro do giro no lugar.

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
├── Motor.h/.cpp        PWM nos pinos da MX1508 (frente, ré, freio, livre)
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
| `gd <graus>` / `ge <graus>` | Gira no próprio eixo para a direita (horário) / esquerda (anti-horário) |
| `s` | Para (freia) |
| `perfil <0\|1\|2>` | Degrau, trapézio ou curva em S (padrão) |
| `v <cm/s>` | Velocidade máxima |
| `a <cm/s²>` | Aceleração máxima |
| `kp`, `ki`, `kd <valor>` | Ganhos do PID de velocidade |
| `kpos <valor>` | Ganho da malha de posição |
| `ksync <valor>` | Ganho do sincronismo |
| `kff <esq> [dir]` | Feedforward em reta (PWM por mm/s); descarta a tabela calibrada |
| `dz <esq> [dir]` | Zona morta da reta (PWM mínimo); descarta a tabela calibrada |
| `partida <esq> [dir]` | PWM para tirar a roda da inércia |
| `ff` | Mostra as tabelas de feedforward calibradas |
| `tol <mm>` | Tolerância de chegada |
| `bitola <mm>` | Distância entre os centros das rodas, usada no giro |
| `pwm <esq> [dir]` | Malha aberta, de -1023 a 1023 |
| `cal` | Mede a curva PWM × velocidade e o PWM de partida de cada roda (robô suspenso) |
| `st` | Estado, posição, velocidade e PWM das rodas |
| `zero` | Zera os encoders |
| `log <0..4>` | Telemetria: 0 desliga, 1 posição, 2 velocidade, 3 PWM, 4 CSV |
| `cfg` | Mostra os parâmetros |
| `save` / `load` / `default` | Salva na flash, carrega da flash, volta ao padrão |

### Ganhos de controle

| Parâmetro | Padrão | O que faz |
|---|---|---|
| `kp` | 0,8 | Proporcional do PID de velocidade: reage ao erro do momento. 10 mm/s abaixo do comando somam 8 de PWM. |
| `ki` | 4,0 | Integral: acumula o erro ao longo do tempo. 10 mm/s abaixo por 1 s somam 40 de PWM. Compensa o peso do robô no chão, já que a calibração é feita com ele suspenso. |
| `kd` | 0 | Derivativo: desligado de propósito. A velocidade medida com 20 furos oscila um pouco, e o derivativo amplificaria isso, fazendo o motor trepidar. |
| `kpos` | 4,0 | Malha de posição: 1 cm de atraso em relação à referência soma 40 mm/s ao comando de velocidade. Garante a distância final. |
| `ksync` | 3,0 | Sincronismo: 1 cm de diferença entre as rodas tira 30 mm/s da que está à frente e soma 30 mm/s à outra. Mantém o robô reto e o giro centrado. |

Para ver se o robô segue bem a referência, use `log 2` e o Serial Plotter: `vesq` e `vdir` devem acompanhar `vref` de perto. Se aparecer algum destes sintomas, ajuste:

| Sintoma | Ajuste |
|---|---|
| A roda oscila ou trepida em velocidade constante | Reduza `kp` (ex.: `kp 0.5`) |
| A velocidade fica sempre um pouco abaixo da referência | Aumente `ki` (ex.: `ki 6`) |
| Oscilação lenta: a roda passa da velocidade e volta | Reduza `ki` |
| O robô para antes ou depois do alvo | Ajuste `kpos` |
| O robô puxa para um lado | Aumente `ksync` |

Depois de ajustar, salve com `save`.

### Primeiros passos

1. **Sentido dos motores**: com o robô suspenso, envie `pwm 600`. As duas rodas devem girar para frente. Se uma girar ao contrário, inverta `LEFT_MOTOR_INVERTED` ou `RIGHT_MOTOR_INVERTED` em `config.h` (ou troque os fios do motor). Pare com `s`.
2. **Encoders**: gire cada roda com a mão e confira com `st` se a posição muda. Uma volta deve dar cerca de 20,4 cm (com roda de 65 mm).
3. **Calibração**: ainda suspenso, envie `cal` (leva cerca de 40 s). Na primeira fase, o PWM sobe a partir do repouso até cada roda girar, o que dá o PWM de partida. Na segunda, o PWM desce do máximo até as rodas pararem, medindo a velocidade em cada degrau. Depois envie `save`. O comando `ff` mostra as tabelas medidas.
4. **Primeiro deslocamento**: no chão, envie `f 50`. Ao final, aparece a distância percorrida por cada roda e o erro.
5. **Comparação dos perfis**: envie `log 2` e abra o **Serial Plotter**. Repita `f 100` com `perfil 0`, `perfil 1` e `perfil 2` para ver a diferença na partida e na parada. Com `log 1` aparecem as posições.
6. **Ajuste fino**: se o comportamento não estiver bom, veja a seção [Ganhos de controle](#ganhos-de-controle).

7. **Giro**: meça a distância entre os centros das bandas de rodagem das rodas e envie `bitola <mm>`. Teste com `gd 360` (ou `gd 720`, para ver melhor o erro): o robô deve voltar à orientação inicial. Se girar a mais ou a menos, corrija com `nova bitola = bitola × ângulo comandado / ângulo realizado` e salve com `save`. A precisão do giro é menor que a do deslocamento em linha reta: o arco de 90° tem só cerca de 20 contagens de encoder, e as rodas escorregam um pouco no giro.

Para analisar os dados numa planilha ou em Python, use `log 4`: o firmware imprime um CSV com tempo, referências, posições, velocidades e PWM.

## Observações

- A MX1508 funciona de 2 a 10 V e perde pouca tensão, então uma única 18650 (3,7 a 4,2 V) alimenta os motores diretamente. A L298N não serve nesse caso: perde cerca de 2 V e precisa de uns 7 V na entrada para a parte lógica funcionar.
- A MX1508 não tem proteção contra inversão de polaridade: ligar + e − trocados queima o chip.
- O GND da MX1508 precisa estar ligado ao GND do ESP32.
- Evite o GPIO 12 para os encoders: é um pino de *strapping* do ESP32 e, em nível alto durante o boot, faz a flash ser alimentada com 1,8 V e o ESP32 não inicia nem aceita gravação. Por isso os encoders usam os GPIOs 18 e 19.
- O ESP32 trabalha com 3,3 V. Verifique se o sinal de saída dos encoders é compatível antes de ligá-lo direto nos GPIOs.
- Com a ponte H alimentada abaixo do ideal, a velocidade máxima cai. Se o PWM saturar em 1023 durante o cruzeiro (veja com `log 3`), reduza a velocidade com `v`.
