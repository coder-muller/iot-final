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
