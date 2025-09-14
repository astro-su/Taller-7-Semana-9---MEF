int s1 = 30, s2 = 31, s3 = 32, s4 = 33;
int der = 22, izq = 23;

enum Estado {
  Espera1 = 0,        // quieto en S1
  Espera3,            // quieto en S3
  Movimiento2,        // S1 -> S2 (izquierda)
  Retorno1,           // regreso a S1 (derecha)
  MovimientoIzquierda,// S1 -> S4 (izquierda)
  MovimientoIzquierda2,   // S3 -> S4 (izquierda)
  MovimientoIzquierda23,  // S3 -> S2 (derecha)
  Retornohacia3,      // regreso a S3 (izq desde S2, der desde S4)
  Pausa               
};
Estado estado = Espera1;
Estado estadoPrevio = Espera1; // para reanudar despues de pausa
int destino = 0; 

#define NX Serial2

void nxSend(const String& cmd) { NX.print(cmd); NX.write(0xFF); NX.write(0xFF); NX.write(0xFF); }

const char* estadoToText(Estado e) {
  switch (e) {
    case Espera1: return "En S1";
    case Espera3: return "En S3";
    case Movimiento2: return "S1->S2";
    case Retorno1: return "Retorno->S1";
    case MovimientoIzquierda: return "S1->S4";
    case MovimientoIzquierda2: return "S3->S4";
    case MovimientoIzquierda23: return "S3->S2";
    case Retornohacia3: return "Retorno->S3";
    case Pausa: return "PAUSA";
  }
  return "Desconocido";
}

void printEstado() {
  String txt = String("Estado: ") + estadoToText(estado);
  Serial.println(txt);
  nxSend("t0.txt=\"" + txt + "\"");
}

void setBanda(int d, int i) { digitalWrite(der, d); digitalWrite(izq, i); }

void setEstado(Estado nuevo) {
  if (estado != nuevo) {
    estado = nuevo;
    printEstado();
  }
}

void setup() {
  pinMode(s1, INPUT); pinMode(s2, INPUT); pinMode(s3, INPUT); pinMode(s4, INPUT);
  pinMode(der, OUTPUT); pinMode(izq, OUTPUT);
  setBanda(LOW, LOW);  

  Serial.begin(9600);
  NX.begin(9600);

  if (digitalRead(s1) == HIGH) setEstado(Espera1);
  else if (digitalRead(s3) == HIGH) setEstado(Espera3);
  else setEstado(Espera1);
}

// nextion:
String nxBuf;

void pausarToggle() {
  if (estado == Pausa) {
    nxSend("b4.txt=\"PAUSA\"");
    setEstado(estadoPrevio);
  } else if (
    estado==Movimiento2 || estado==MovimientoIzquierda || 
    estado==Retorno1   || estado==MovimientoIzquierda2 || 
    estado==MovimientoIzquierda23 || estado==Retornohacia3
  ) {
    estadoPrevio = estado;
    nxSend("b4.txt=\"RESUME\"");
    setEstado(Pausa);
  }
}

void handleCmd(const String& cmd) {
 
  if (cmd.indexOf("PAUSA") >= 0) { pausarToggle(); return; }


  if (estado == Espera1 && digitalRead(s1) == HIGH) {
    if (cmd.indexOf("S1S2") >= 0 || cmd == "S2") { destino = 2; setEstado(Movimiento2); return; }
    if (cmd.indexOf("S1S4") >= 0 || cmd == "S4") { destino = 4; setEstado(MovimientoIzquierda); return; }
  }

  
  if (estado == Espera3 && digitalRead(s3) == HIGH) {
    if (cmd.indexOf("S3S2") >= 0 || cmd == "S2") { destino = 2; setEstado(MovimientoIzquierda23); return; }
    if (cmd.indexOf("S3S4") >= 0 || cmd == "S4") { destino = 4; setEstado(MovimientoIzquierda2);  return; }
  }
}

void pollNextion() {
  while (NX.available()) {
    char c = (char)NX.read();
    if (c == '\r' || c == '\n' || (uint8_t)c == 0xFF) {
      if (nxBuf.length() > 0) { handleCmd(nxBuf); nxBuf = ""; }
    } else if (isPrintable(c)) {
      nxBuf += c;
      if (nxBuf.endsWith("S1S2") || nxBuf.endsWith("S1S4") ||
          nxBuf.endsWith("S3S2") || nxBuf.endsWith("S3S4") ||
          nxBuf == "S2" || nxBuf == "S4" || nxBuf == "PAUSA") {
        handleCmd(nxBuf); nxBuf = "";
      }
      if (nxBuf.length() > 24) nxBuf.remove(0, nxBuf.length()-8);
    }
  }
}

void loop() {
  pollNextion();
  switch (estado) {
    case Espera1:
      setBanda(LOW, LOW);
      break;

    case Espera3:
      setBanda(LOW, LOW);
      break;

    case Movimiento2: // S1 -> S2 (izquierda)
      setBanda(LOW, HIGH);
      if (digitalRead(s2) == HIGH) setEstado(Retorno1);
      break;

    case MovimientoIzquierda: // S1 -> S4 (izquierda)
      setBanda(LOW, HIGH);
      if (digitalRead(s4) == HIGH) setEstado(Retorno1);
      break;

    case Retorno1: // -> S1 (derecha)
      setBanda(HIGH, LOW);
      if (digitalRead(s1) == HIGH) { setBanda(LOW, LOW); destino = 0; setEstado(Espera1); }
      break;

    case MovimientoIzquierda2: // S3 -> S4 (izquierda)
      setBanda(LOW, HIGH);
      if (digitalRead(s4) == HIGH) setEstado(Retornohacia3);
      break;

    case MovimientoIzquierda23: // S3 -> S2 (derecha)
      setBanda(HIGH, LOW);
      if (digitalRead(s2) == HIGH) setEstado(Retornohacia3);
      break;

    case Retornohacia3: // -> S3 (izq sdesde S2, der desde S4)
      if (destino == 2) setBanda(LOW, HIGH);  // S2 -> S3
      else              setBanda(HIGH, LOW);  // S4 -> S3
      if (digitalRead(s3) == HIGH) { setBanda(LOW, LOW); destino = 0; setEstado(Espera3); }
      break;

    case Pausa:
      setBanda(LOW, LOW); 
      break;
  }
}
