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
| Encoder direito | 12 |
| Encoder esquerdo | 14 |
| L298N IN1 (motor esquerdo) | 27 |
| L298N IN2 (motor esquerdo) | 26 |
| L298N IN3 (motor direito) | 25 |
| L298N IN4 (motor direito) | 33 |

IN1/IN2 controlam o motor esquerdo (OUT1/OUT2), e IN3/IN4 o motor direito (OUT3/OUT4). Como ENA e ENB não estão ligados ao ESP32, eles ficam com os jumpers da placa (sempre habilitados), e o PWM é aplicado diretamente nos pinos IN.

### Resolução dos encoders

Cada disco tem 20 furos, ou seja, **20 pulsos por volta** (40 se contar as bordas de subida e descida). A distância percorrida por pulso é:

```
distância_por_pulso = (π × diâmetro_da_roda) / pulsos_por_volta
```

Exemplo: com uma roda de 65 mm e 20 pulsos por volta, cada pulso equivale a cerca de 10,2 mm.

## Técnicas de controle

- **Controle PID de velocidade** em cada roda, com a velocidade medida pelos encoders.
- **Controle de posição** com base na contagem acumulada de pulsos, até atingir a distância desejada.
- **Perfil de velocidade (rampa trapezoidal)** para acelerar e desacelerar de forma gradual, suavizando a partida e a parada.
- **Sincronização das rodas**: correção da diferença de pulsos entre as rodas para manter o robô em linha reta.

## Observações

- A L298N tem uma queda de tensão de cerca de 2 V. Para que os motores recebam algo próximo de 5 V, a alimentação da ponte precisa ser maior que isso. Uma única 18650 (3,7 a 4,2 V) alimentando a ponte deixaria só uns 2 V nos motores, o que pode não bastar para tirá-los da inércia.
- O GPIO 12 é um pino de *strapping* do ESP32: se estiver em nível alto durante o boot, o ESP32 pode não iniciar. Se o módulo do encoder direito mantiver a saída em alto quando o furo estiver alinhado, considere trocar de pino ou desligar o encoder durante o boot.
- O ESP32 trabalha com 3,3 V. Verifique se o sinal de saída dos encoders é compatível antes de ligá-lo direto nos GPIOs.
- Use interrupções nos pinos dos encoders para não perder pulsos.
