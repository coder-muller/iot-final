# Semáforo Inteligente para Cruzamento em T

Projeto final da unidade curricular de **Internet das Coisas (IoT)**.

## 1. Identificação

**Título:** Semáforo Inteligente para Cruzamento em T

**Integrantes:**

- Arthur Ortiz
- Derek Cavalcanti
- Eric Bauer
- Guilherme Coelho
- Iago Gomes

**Modalidade:** implementação física (Arduino Uno + protoboard).

## 2. Descrição

O projeto simula o cruzamento de uma avenida movimentada com uma rua lateral que chega nela em formato de "T".
A avenida tem dois semáforos (um para cada sentido) e a rua lateral tem um terceiro semáforo.

**O problema:** num semáforo comum, o tempo de cada via é fixo. Se a rua lateral recebe verde mesmo quando não há
ninguém esperando, a avenida para à toa e o trânsito acumula. Se ela recebe pouco tempo, quem está na lateral espera demais.

**A solução:** um sensor ultrassônico fica na rua lateral e detecta quando um carro chega. A avenida permanece no verde
por padrão e só libera a lateral quando existe um carro esperando. O verde da lateral dura o necessário: fecha cedo se
o carro já passou e tem um limite máximo para não travar a avenida.

**Utilidade:** menos tempo parado na avenida principal, menos espera na rua lateral e um ciclo que se adapta ao
movimento real, em vez de um temporizador fixo.

## 3. Componentes e ferramentas

| Item | Qtd. | Função |
|---|---|---|
| Arduino Uno | 1 | Placa de desenvolvimento que roda o sketch |
| Protoboard | 1 | Montagem do circuito sem solda |
| Sensor ultrassônico HC-SR04 | 1 | Detecta a presença de carro na rua lateral |
| LEDs vermelho, amarelo e verde | 6 (2 conjuntos) | Semáforos A e B da avenida principal |
| Módulo semáforo de LED (vermelho, amarelo, verde) | 1 | Semáforo T da rua lateral |
| Jumpers macho-macho e macho-fêmea | vários | Ligações entre placa, protoboard e componentes |
| Cabo USB | 1 | Alimentação e gravação do sketch |
| Arduino IDE | - | Escrita, compilação e envio do código; Monitor Serial para acompanhar os estados |

### Ligações (pinos do Arduino)

| Pino | Ligado a |
|---|---|
| 2, 3, 4 | Semáforo A: vermelho, amarelo, verde |
| 5, 6, 7 | Semáforo B: vermelho, amarelo, verde |
| 8, 9, 10 | Semáforo T (rua lateral): vermelho, amarelo, verde |
| 11 | HC-SR04 `TRIG` |
| 12 | HC-SR04 `ECHO` |
| 5V / GND | Alimentação do HC-SR04 e GND comum dos LEDs |

## 4. Funcionamento

O semáforo funciona como uma **máquina de estados** com seis etapas que se repetem:

| # | Estado | Avenida (A e B) | Rua lateral (T) | Quando muda |
|---|---|---|---|---|
| 0 | `PRINCIPAL_VERDE` | verde | vermelho | Carro detectado **e** avenida já ficou 10 s no verde |
| 1 | `PRINCIPAL_AMARELO` | amarelo | vermelho | Após 2 s |
| 2 | `VERMELHO_ANTES_T` | vermelho | vermelho | Após 1 s (intervalo de segurança) |
| 3 | `T_VERDE` | vermelho | verde | Sem carro e mínimo de 5 s cumprido, **ou** 15 s no máximo |
| 4 | `T_AMARELO` | vermelho | amarelo | Após 2 s |
| 5 | `VERMELHO_ANTES_PRINCIPAL` | vermelho | vermelho | Após 1 s, volta ao estado 0 |

Pontos importantes:

- **Detecção do carro:** o HC-SR04 mede a distância a cada ciclo. Considera-se que há carro quando o objeto está a
  menos de 10 cm por **3 leituras seguidas**. Isso evita que um ruído ou uma leitura isolada mude o semáforo.
- **Verde mínimo da avenida (10 s):** mesmo com fila na lateral, a avenida não perde o verde logo depois de recebê-lo.
- **Verde da lateral entre 5 s e 15 s:** fecha quando o carro sai do sensor (depois do mínimo) e nunca passa do máximo.
- **Tudo vermelho por 1 s:** em toda troca as duas vias ficam fechadas por um instante, como num semáforo real.
- **Sem travar a placa:** o tempo é controlado com `millis()`, então o Arduino continua lendo o sensor enquanto espera.
- **Monitor Serial (9600 baud):** a cada troca o código imprime `Estado: N`, com o número da tabela acima.

## 5. Código-fonte (sketch)

Arquivo: [`code/semaforo.ino`](code/semaforo.ino)

Resumo do que cada parte faz:

| Trecho | O que faz |
|---|---|
| Constantes no topo | Pinos dos LEDs e do sensor, distância de detecção (10 cm), nº de leituras para confirmar (3) e os tempos de cada fase |
| `enum Estado` | Lista os seis estados da máquina de estados |
| `setLuz`, `principal`, `viaT` | Acendem a cor pedida (`'R'`, `'Y'`, `'G'`) e apagam as outras; `principal` controla A e B juntos |
| `medirCm()` | Dispara o pulso no `TRIG`, mede o eco no `ECHO` com `pulseIn` e converte para centímetros. Sem eco, devolve 999 (nada à frente) |
| `temCarro()` | Conta leituras seguidas abaixo de 10 cm e só retorna `true` depois de 3 |
| `mudar(novo)` | Troca o estado, guarda o horário da troca, acende as luzes do novo estado e escreve no Monitor Serial |
| `setup()` | Configura os pinos, abre a Serial e começa com a avenida no verde |
| `loop()` | Calcula há quanto tempo está no estado atual, lê o sensor e decide se é hora de passar para o próximo estado |

```cpp
const int A_R = 2, A_Y = 3, A_G = 4;
const int B_R = 5, B_Y = 6, B_G = 7;
const int T_R = 8, T_Y = 9, T_G = 10;
const int TRIG = 11, ECHO = 12;
const float DIST_CARRO_CM = 10.0;
const int   LEITURAS_CONFIRMA = 3;
const unsigned long VERDE_MIN_PRINCIPAL = 10000;
const unsigned long AMARELO = 2000;
const unsigned long TUDO_VERMELHO = 1000;
const unsigned long VERDE_MIN_T = 5000;
const unsigned long VERDE_MAX_T = 15000;

enum Estado {
  PRINCIPAL_VERDE,
  PRINCIPAL_AMARELO,
  VERMELHO_ANTES_T,
  T_VERDE,
  T_AMARELO,
  VERMELHO_ANTES_PRINCIPAL
};

Estado estado = PRINCIPAL_VERDE;
unsigned long inicioEstado = 0;
int contDeteccao = 0;

void setLuz(int r, int y, int g, char cor) {
  digitalWrite(r, cor == 'R');
  digitalWrite(y, cor == 'Y');
  digitalWrite(g, cor == 'G');
}

void principal(char cor) {
  setLuz(A_R, A_Y, A_G, cor);
  setLuz(B_R, B_Y, B_G, cor);
}

void viaT(char cor) {
  setLuz(T_R, T_Y, T_G, cor);
}

float medirCm() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long dur = pulseIn(ECHO, HIGH, 25000);
  if (dur == 0) return 999;
  return dur * 0.0343 / 2.0;
}

bool temCarro() {
  float d = medirCm();
  if (d < DIST_CARRO_CM) contDeteccao++;
  else contDeteccao = 0;
  return contDeteccao >= LEITURAS_CONFIRMA;
}

void mudar(Estado novo) {
  estado = novo;
  inicioEstado = millis();
  switch (novo) {
    case PRINCIPAL_VERDE: principal('G'); viaT('R'); break;
    case PRINCIPAL_AMARELO: principal('Y'); viaT('R'); break;
    case VERMELHO_ANTES_T: principal('R'); viaT('R'); break;
    case T_VERDE: principal('R'); viaT('G'); break;
    case T_AMARELO: principal('R'); viaT('Y'); break;
    case VERMELHO_ANTES_PRINCIPAL: principal('R'); viaT('R'); break;
  }
  Serial.print("Estado: ");
  Serial.println(novo);
}

void setup() {
  int leds[] = {A_R, A_Y, A_G, B_R, B_Y, B_G, T_R, T_Y, T_G};
  for (int p : leds) pinMode(p, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  Serial.begin(9600);
  mudar(PRINCIPAL_VERDE);
}

void loop() {
  unsigned long t = millis() - inicioEstado;
  bool carro = temCarro();

  switch (estado) {
    case PRINCIPAL_VERDE:
      if (carro && t >= VERDE_MIN_PRINCIPAL) mudar(PRINCIPAL_AMARELO);
      break;
    case PRINCIPAL_AMARELO:
      if (t >= AMARELO) mudar(VERMELHO_ANTES_T);
      break;
    case VERMELHO_ANTES_T:
      if (t >= TUDO_VERMELHO) mudar(T_VERDE);
      break;
    case T_VERDE:
      if ((t >= VERDE_MIN_T && !carro) || t >= VERDE_MAX_T) mudar(T_AMARELO);
      break;
    case T_AMARELO:
      if (t >= AMARELO) mudar(VERMELHO_ANTES_PRINCIPAL);
      break;
    case VERMELHO_ANTES_PRINCIPAL:
      if (t >= TUDO_VERMELHO) mudar(PRINCIPAL_VERDE);
      break;
  }

  delay(60);
}
```

## 6. Evidências

### Montagem

Arduino Uno ligado à protoboard. À esquerda, os semáforos A e B da avenida (no verde); à direita, o módulo do
semáforo T da rua lateral (no vermelho) e, atrás dele, o sensor HC-SR04.

![Montagem do semáforo inteligente](evidencias/montagem.jpeg)

### Funcionamento

Vídeo (22 s): [`evidencias/funcionamento.mp4`](evidencias/funcionamento.mp4)

No vídeo, a avenida começa no verde e a rua lateral no vermelho. Um objeto é colocado na frente do sensor, simulando um
carro na rua lateral: a avenida passa para amarelo e depois vermelho, e o semáforo T abre no verde. Quando o objeto é
retirado, o T passa por amarelo e vermelho e a avenida volta ao verde.

## 7. Como reproduzir

1. Monte o circuito conforme a tabela de ligações da seção 3.
2. Abra `code/semaforo.ino` na Arduino IDE, selecione a placa **Arduino Uno** e a porta USB.
3. Clique em **Carregar**.
4. Abra o **Monitor Serial** em 9600 baud para ver os estados.
5. Aproxime a mão ou um objeto a menos de 10 cm do sensor (após os 10 s iniciais) para liberar a rua lateral.
