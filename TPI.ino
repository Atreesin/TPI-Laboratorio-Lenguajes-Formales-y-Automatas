#include <Keypad.h>
#include <LiquidCrystal.h> // Libreria para que funcione el LCD
#include <DHT.h>    // importa la Librerias DHT
#include <DHT_U.h>
#include <EEPROM.h>


//ENTRADAS
const int teclado_A = 12;
const int teclado_B = 11;
const int teclado_C = 8;
const int teclado_D = 7;
const int teclado_1 = 6;
const int teclado_2 = 5;
const int teclado_3 = 4;
const int sensor_LDR = A3;
const int sensor_DHT = A4;
const int sensor_PIR = A5;
const int btn = A0;

//SALIDAS
const int spk = 3;
const int led = 13;

//SPK
//int frecuencia=220;    // frecuencia correspondiente a la nota La
int contador;          // variable para el contador
float m = 1.059; //1.059;

//sirena
//unsigned long previous_Millis = 0;
int frecuencia = 500;
int step = 50;


//LCD
LiquidCrystal lcd(2, 0, A1, A2, 10, 9); // RS=2 , E=0, A1=D4, A2=D5, 10=D6, 9= D7 esta linea muestra en que pines debe ir conectado la pantalla LCD a nuestro Arduino
bool principal = true;
int timer_LCD = 0;


//KEYPAD
const byte ROWS = 4;
const byte COLS = 3;
char keys[ROWS][COLS] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};
byte rowPins[ROWS] = {teclado_A, teclado_B, teclado_C, teclado_D}; //Filas(pines del 7,8 y 12, 13)
byte colPins[COLS] = {teclado_1, teclado_2, teclado_3}; //Columnas (pines del 4 al 6)
Keypad keypad = Keypad( makeKeymap(keys), rowPins, colPins, ROWS, COLS );

//DHT
float temperatura;
float humedad;
DHT dht(sensor_DHT, DHT11);

//LDR
const long A = 1000;     //Resistencia en oscuridad en KΩ
const int B = 15;        //Resistencia a la luz (10 Lux) en KΩ
const int Rc = 10;       //Resistencia calibracion en KΩ
int V;
int iluminacion;

//PIR
int movimiento;

//ALARMA CONFIGURACION
char codigo[5];
String codigo_Input = "";
String codigo_Temp = "";
int intentos_Fallidos = 0;
bool bloqueado; // si se bloquea el sistema
bool cambiando_Codigo = false;
bool alerta = false;
bool alarma_Activada = true;

unsigned long tiempoAnterior = 0;
const unsigned long intervalo = 5;
int alarma_Contador = 0;
int alarma_hz = 440;
bool alarmaActiva = false;

//CLIMAT
bool aire_AC = false;
bool calefaccion = false;
int temperatura_deseada = 24;
int temperatura_actual = 0;

///////////////////////////////////////////////////////////////////////
//                                                                   //
//                   ESTADOS DE AUTOMATAS                            //
//                                                                   //
///////////////////////////////////////////////////////////////////////

// ILUMINACION
enum Estado_ILUM {
  ILUMINADO,
  OSCURO
};
Estado_ILUM ilum_Actual = ILUMINADO;

//ALARMA INCENDIO
enum Estado_INCEN {
  NORMAL,
  FUEGO
};
Estado_INCEN incen_Actual = NORMAL;

//ALARMA INTRUSO
enum Estado_ALARM {
  INACTIVA,
  INTRUSO
};
Estado_ALARM alarm_Actual = INACTIVA;

//CONTROL ALARMA
enum Estado_CONTROL {
  ALARMA_ACTIVADA,
  INPUT_1,
  INPUT_2,
  INPUT_3,
  INPUT_4,
  ESPERA,
  SEQ1,
  SEQ2,
  CAPTURA,
  DIGITO_1,
  DIGITO_2,
  DIGITO_3,
  DIGITO_4,
  PREGUNTA
};
Estado_CONTROL control_Actual = ALARMA_ACTIVADA;

//CLIMATIZACION
enum Estado_CLIMAT {
  AGRADABLE,
  FRIO,
  CALUROSO
};
Estado_CLIMAT climat_Actual = AGRADABLE;

///////////////////////////////////////////////////////////////////////
//                                                                   //
//                      FUNCIONES AUX                                //
//                                                                   //
///////////////////////////////////////////////////////////////////////
void actualizarLCD() {
  if (timer_LCD >= 20) {
    principal = !principal;
    timer_LCD = 0;
  } else {
    timer_LCD += 1;
  }

  if (principal) {
    lcd.setCursor(0, 0);
    lcd.print("T: ");
    lcd.print(temperatura);
    lcd.print("C  ");
    lcd.setCursor(10, 0);
    lcd.print("RH%: ");
    lcd.print(humedad);
    lcd.setCursor(0, 1);
    lcd.print("ILUM: ");
    lcd.print(iluminacion);
    lcd.print("  ");
    lcd.setCursor(11, 1);
    lcd.print("MOV: ");
    lcd.print((movimiento == HIGH) ? "SI  " : "NO  ");

  } else {
    lcd.setCursor(0, 0);
    lcd.print("CALEF: ");
    lcd.print((calefaccion) ? "ON  " : "OFF ");

    lcd.setCursor(11, 0);
    lcd.print("A/AC: ");
    lcd.print((aire_AC) ? "ON  " : "OFF ");

    lcd.setCursor(0, 1);
    lcd.print("ALM: ");
    lcd.print((alarma_Activada) ? "ACTIV" : "DESAC");

    lcd.setCursor(11, 1);
    lcd.print(" LUZ: ");
    lcd.print((iluminacion < 100) ? "ON " : "OFF");
  }
}

void actualizarIlum() {
  V = analogRead(sensor_LDR);
  //ilum = ((long)(1024 - V) * A * 10) / ((long)B * Rc * V); //usar si LDR entre GND y A3
  iluminacion = ((long)V * A * 10) / ((long)B * Rc * (1024 - V)); //usar si LDR entre A0 y Vcc (como en el esquema anterior)
}

void actualizarDHT() {
  temperatura = dht.readTemperature();  // obtencion de valor de temperatura
  humedad = dht.readHumidity();   // obtencion de valor de humedad
}

void actualizarMovimiento() {
  movimiento = digitalRead(sensor_PIR);
}

void activarAlarmaIncendio() {
  lcd.setCursor(3, 2);
  lcd.print("!!!INCENDIO!!!");

  for (contador = 0, frecuencia = 220; contador < 12; contador++)
  {
    frecuencia = frecuencia * m;
    tone(spk, frecuencia);
    delay(50);
  }

  delay(50);
  for (contador = 0, frecuencia = 431; contador < 12; contador++)
  {
    frecuencia = frecuencia / m;
    tone(spk, frecuencia);
    delay(25);
  }
  delay(50);
  noTone(spk);
  lcd.setCursor(3, 2);
  lcd.print("              ");
}

//modifica el valor que hace sonar la alarma y muestra la alerta de instruso en pantalla
void activarAlarmaIntruso() {
  lcd.setCursor(3, 2);
  lcd.print("!!!INTRUSO!!!");
  alerta = true;
}

void desactivarAlarmaIntruso() {
  if (alerta) {
    lcd.setCursor(3, 2);
    lcd.print("              ");
  }
  noTone(spk);
  alarma_Contador = 0;
  alarma_hz = 440;
  tiempoAnterior = millis();
  alerta = false;
}

//hace sonar la alarma de intruso
void actualizarAlarmaIntruso() {
  if (!alerta) return;  // si no está activa, no hace nada

  unsigned long ahora = millis();

  if (ahora - tiempoAnterior >= intervalo) {
    tiempoAnterior = ahora;

    if (alarma_Contador < 12) {
      alarma_hz += step;
      tone(spk, alarma_hz);
      alarma_Contador++;
    } else {
      noTone(spk);
      alarma_Contador = 0;
      alarma_hz = 440;
      tiempoAnterior = millis();
      alerta = false;
    }
  }
}

// calcula el indice de confort termico con la temperatura y la humedad relativa
float calcularTHI(float T, float RH) {
  return T - 0.55 * (1 - 0.01 * RH) * (T - 14.5);
}


void encenderCalefaccion(int temp) {
  if (calefaccion && temperatura_actual == temp) return;

  Serial.print("Temperatura de la Habitacion: ");
  Serial.println(temperatura);
  Serial.print("Humedad de la Habitacion: ");
  Serial.println(humedad);
  Serial.print("THI Calculado: ");
  Serial.println(calcularTHI(temperatura, humedad));
  Serial.print("encendiendo calefaccion en: ");
  Serial.println(temp);

  temperatura_actual = temp;
  calefaccion = true;
  tone(spk, 932);

  lcd.setCursor(1, 3);
  lcd.print("CALEF. ON T= ");
  lcd.print(temp);
  delay(50);

  lcd.setCursor(1, 3);
  lcd.print("                    ");
  delay(30);

  lcd.setCursor(1, 3);
  lcd.print("CALEF. ON T= ");
  lcd.print(temp);
  delay(50);

  noTone(spk);
  lcd.setCursor(1, 3);
  lcd.print("                    ");
}

void encenderAireAC(int temp) {
  if (aire_AC && temperatura_actual == temp) return;

  Serial.print("Temperatura de la Habitacion: ");
  Serial.println(temperatura);
  Serial.print("Humedad de la Habitacion: ");
  Serial.println(humedad);
  Serial.print("THI Calculado: ");
  Serial.println(calcularTHI(temperatura, humedad));
  Serial.print("encendio aire acondicionado en: ");
  Serial.println(temp);

  temperatura_actual = temp;
  aire_AC = true;
  tone(spk, 932);

  lcd.setCursor(1, 3);
  lcd.print("AIRE/AC. ON T= ");
  lcd.print(temp);
  delay(50);

  lcd.setCursor(1, 3);
  lcd.print("                    ");
  delay(30);

  lcd.setCursor(1, 3);
  lcd.print("AIRE/AC. ON T= ");
  lcd.print(temp);
  delay(50);

  noTone(spk);
  lcd.setCursor(1, 3);
  lcd.print("                    ");
}

void apagarCalefaccion() {
  if (!calefaccion) return;

  Serial.print("Temperatura de la Habitacion: ");
  Serial.println(temperatura);
  Serial.print("Humedad de la Habitacion: ");
  Serial.println(humedad);
  Serial.print("THI Calculado: ");
  Serial.println(calcularTHI(temperatura, humedad));
  Serial.println("apagando calefaccion");

  temperatura_actual = 0;
  calefaccion = false;
  tone(spk, 220);

  lcd.setCursor(1, 3);
  lcd.print("CALEFACCION OFF");
  delay(50);

  lcd.setCursor(1, 3);
  lcd.print("                    ");
  delay(30);

  lcd.setCursor(1, 3);
  lcd.print("CALEFACCION OFF");
  delay(50);

  lcd.setCursor(1, 3);
  lcd.print("                    ");
  delay(30);

  lcd.setCursor(1, 3);
  lcd.print("CALEFACCION OFF");
  delay(50);

  noTone(spk);
  lcd.setCursor(1, 3);
  lcd.print("                    ");
}

void apagarAireAC() {
  if (!aire_AC) return;

  Serial.print("Temperatura de la Habitacion: ");
  Serial.println(temperatura);
  Serial.print("Humedad de la Habitacion: ");
  Serial.println(humedad);
  Serial.print("THI Calculado: ");
  Serial.println(calcularTHI(temperatura, humedad));
  Serial.println("apagando aire");

  temperatura_actual = 0;
  aire_AC = false;
  tone(spk, 220);

  lcd.setCursor(1, 3);
  lcd.print("AIRE/AC. OFF");
  delay(50);

  lcd.setCursor(1, 3);
  lcd.print("                    ");
  delay(30);

  lcd.setCursor(1, 3);
  lcd.print("AIRE/AC. OFF");
  delay(50);

  lcd.setCursor(1, 3);
  lcd.print("                    ");
  delay(30);

  lcd.setCursor(1, 3);
  lcd.print("AIRE/AC. OFF");
  delay(50);

  noTone(spk);
  lcd.setCursor(1, 3);
  lcd.print("                    ");
}

int encriptar(int N) {
  // encripta de la forma f(x)= (7x+3) mod 10
  return ((7 * N) + 3) % 10;
}

int desencriptar(int N) {
  // desencripta con la inversa f'(x) = 3x+1 (mod 10)
  return (3 * N + 1) % 10;
}

//lee si hay un codigo almacenado en la memoria EEPROM
bool hayCodigoGuardado() {
  for (int i = 0; i < 4; i++) {
    byte valor = EEPROM.read(i);
    if (valor == 0xFF) return false;
    codigo[i] = char(valor);
  }
  codigo[4] = '\0';
  return true;
}

//compara si el codigo ingresado es igual al codigo almacenado desencriptado
bool comprobarCodigo(String Cod) {
  for (int i = 0; i < 4; i++) {
    int x = desencriptar(codigo[i] - '0');
    int y = Cod[i] - '0';
    if (y != x) return false;
  }
  return true;
}

//si el codigo guardado en memoria es distinto al ingresado lo modifica, sino no hace nada
void actualizarCodigo(String Cod) {
  for (int i = 0; i < 5; i++) {
    EEPROM.update(i, Cod[i]);
  }
}


//SOLO TEST

void borrarCodigo() {
  for (int i = 0; i < 5; i++) {
    EEPROM.write(i, 0xFF);
  }
}


///////////////////////////////////////////////////////////////////////
//                                                                   //
//                         AUTOMATAS                                 //
//                                                                   //
///////////////////////////////////////////////////////////////////////
void autAlarmaIncendio() {
  //salidas
  if (incen_Actual == NORMAL) {
    autClimatizacion();
  } else {
    apagarCalefaccion();
    apagarAireAC();
    activarAlarmaIncendio();
  }

  //transiciones
  switch (incen_Actual) {
    case NORMAL:
      if (temperatura >= 50) incen_Actual = FUEGO;
      break;

    case FUEGO:
      if (temperatura < 50) incen_Actual = NORMAL;
      break;
  }

}

void autIluminacion() {
  //salidas
  digitalWrite(led, (ilum_Actual == OSCURO) ? HIGH : LOW);

  //transiciones
  switch (ilum_Actual) {
    case ILUMINADO:
      if (iluminacion < 100) ilum_Actual = OSCURO;
      break;

    case OSCURO:
      if (iluminacion >= 100) ilum_Actual = ILUMINADO;
      break;
  }
}

void autClimatizacion() {
  float thi = calcularTHI(temperatura, humedad);

  //salidas
  if (climat_Actual == AGRADABLE) {
    apagarCalefaccion();
    apagarAireAC();
  } else if (climat_Actual == FRIO) {
    encenderCalefaccion(temperatura_deseada);
  } else {
    encenderAireAC(temperatura_deseada);
  }

  //transiciones
  switch (climat_Actual) {
    case AGRADABLE:
      if (thi < 18.85500 ) climat_Actual = FRIO;
      if (thi > 22.69000 ) climat_Actual = CALUROSO;
      break;

    case FRIO:
      if (thi >= 20.66250 )climat_Actual = AGRADABLE;
      break;

    case CALUROSO:
      if (thi <= 20.42875 ) climat_Actual = AGRADABLE;
      break;
  }
}


void autAlarmaIntruso() {
  //salidas
  (alarm_Actual == INACTIVA) ? desactivarAlarmaIntruso() : activarAlarmaIntruso();

  //transiciones
  switch (alarm_Actual) {
    case INACTIVA:
      if (alarma_Activada && movimiento) alarm_Actual = INTRUSO;
      break;

    case INTRUSO:
      if (!alarma_Activada) alarm_Actual = INACTIVA;
      break;
  }
}

void autControlAlarma() {
  char key = keypad.getKey();
  if (key == NO_KEY) return;

  //transiciones y salidas
  switch (control_Actual) {
    case ALARMA_ACTIVADA:
      if (isdigit(key)) {
        control_Actual = INPUT_1;
        codigo_Input += key;
        lcd.setCursor(8, 3);
        lcd.print("*   ");
      }
      break;

    case INPUT_1:
      if (isdigit(key)) {
        control_Actual = INPUT_2;
        codigo_Input += key;
        lcd.setCursor(8, 3);
        lcd.print("**  ");
        break;
      }
      if (key == '#') {
        control_Actual = ALARMA_ACTIVADA;
        codigo_Input = "";
        lcd.setCursor(8, 3);
        lcd.print("    ");
      }
      break;

    case INPUT_2:
      if (isdigit(key)) {
        control_Actual = INPUT_3;
        codigo_Input += key;
        lcd.setCursor(8, 3);
        lcd.print("*** ");
        break;
      }
      if (key == '#') {
        control_Actual = INPUT_1;
        codigo_Input.remove(codigo_Input.length() - 1);
        lcd.setCursor(8, 3);
        lcd.print("*   ");
      }
      break;

    case INPUT_3:
      if (isdigit(key)) {
        control_Actual = INPUT_4;
        codigo_Input += key;
        lcd.setCursor(8, 3);
        lcd.print("****");
        Serial.print("Codigo ingresado: ");
        Serial.println(codigo_Input);
        break;
      }
      if (key == '#') {
        control_Actual = INPUT_2;
        codigo_Input.remove(codigo_Input.length() - 1);
        lcd.setCursor(8, 3);
        lcd.print("**  ");
      }
      break;

    case INPUT_4:
      if (key == '*' && comprobarCodigo(codigo_Input)) {
        control_Actual = ESPERA;
        intentos_Fallidos = 0;
        codigo_Input = "";
        alarma_Activada = false;
        Serial.println("Alarma desactivada");
        tone(spk, 440);
        lcd.setCursor(1, 3);
        lcd.print("ALARMA DESACTIVADA");
        delay(50);
        noTone(spk);
        lcd.setCursor(1, 3);
        lcd.print("                    ");
        delay(10);
        lcd.setCursor(1, 3);
        lcd.print("ALARMA DESACTIVADA");
        lcd.setCursor(1, 3);
        delay(50);
        lcd.print("                    ");
        delay(10);
        tone(spk, 880);
        lcd.setCursor(1, 3);
        lcd.print("ALARMA DESACTIVADA");
        lcd.setCursor(1, 3);
        delay(50);
        noTone(spk);
        lcd.print("                    ");
        lcd.setCursor(0, 2);
        lcd.print("                    ");
        break;

      } else if (key == '*' && !comprobarCodigo(codigo_Input) && intentos_Fallidos < 3) {
        control_Actual = ALARMA_ACTIVADA;
        codigo_Input = "";
        intentos_Fallidos += 1;
        Serial.print("codigo incorrecto cant intentos fallidos: ");
        Serial.println(intentos_Fallidos);
        tone(spk, 587);
        lcd.setCursor(1, 3);
        lcd.print("CODIGO INCORRECTO");
        delay(50);
        noTone(spk);
        lcd.setCursor(1, 3);
        lcd.print("                    ");
        delay(10);
        lcd.setCursor(1, 3);
        lcd.print("CODIGO INCORRECTO");
        lcd.setCursor(1, 3);
        delay(50);
        lcd.print("                    ");
        delay(10);
        tone(spk, 392);
        lcd.setCursor(1, 3);
        lcd.print("CODIGO INCORRECTO");
        lcd.setCursor(1, 3);
        delay(50);
        noTone(spk);
        lcd.print("                    ");
        break;

      } else if (key == '*' && !comprobarCodigo(codigo_Input) && intentos_Fallidos >= 3) {
        control_Actual = ALARMA_ACTIVADA;

        codigo_Input = "";
        movimiento = 1;
        Serial.println("Demasiados intentos fallidos.");
        Serial.println("Alarma de Intruso Activada");
        tone(spk, 587);
        lcd.setCursor(1, 3);
        lcd.print("CODIGO INCORRECTO");
        lcd.setCursor(1, 3);
        delay(50);
        noTone(spk);
        lcd.setCursor(1, 3);
        lcd.print("                    ");
        delay(10);
        lcd.setCursor(1, 3);
        lcd.print("CODIGO INCORRECTO");
        lcd.setCursor(1, 3);
        delay(50);
        lcd.print("                    ");
        delay(10);
        tone(spk, 392);
        lcd.setCursor(1, 3);
        lcd.print("CODIGO INCORRECTO");
        lcd.setCursor(1, 3);
        delay(50);
        noTone(spk);
        lcd.print("                    ");
        break;

      } else if (key == '#') {
        control_Actual = INPUT_3;
        codigo_Input.remove(codigo_Input.length() - 1);
        lcd.setCursor(8, 3);
        lcd.print("*** ");
      }
      break;

    case ESPERA:
      if (key == '*') {
        control_Actual = PREGUNTA;
        lcd.setCursor(2, 2);
        lcd.print("ACTIVAR ALARMA?");
        lcd.setCursor(1, 3);
        lcd.print("  SI= * NO = #    ");
        break;
      }
      if (key == '#') {
        control_Actual = SEQ1;
        lcd.setCursor(8, 3);
        lcd.print("#   ");
      }
      break;

    case SEQ1:
      if (key == '#') {
        control_Actual = SEQ2;
        lcd.setCursor(8, 3);
        lcd.print("##  ");

      } else {
        control_Actual = ESPERA;
        lcd.setCursor(8, 3);
        lcd.print("    ");
      }
      break;

    case SEQ2:
      if (key == '#') {
        control_Actual = SEQ2;
        lcd.setCursor(8, 3);
        lcd.print("##  ");

      } else if (key == '*') {
        control_Actual = CAPTURA;
        lcd.setCursor(0, 3);
        lcd.print("NUEVO CODIGO: ");
        Serial.println("ingresando nuevo codigo");
      } else {
        control_Actual = ESPERA;
        lcd.setCursor(8, 3);
        lcd.print("    ");
      }
      break;

    case CAPTURA:
      if (isdigit(key)) {
        control_Actual = DIGITO_1;
        int n = encriptar(key - '0');
        codigo_Temp += n;
        lcd.setCursor(14, 3);
        lcd.print("*   ");
      } else {
        control_Actual = ESPERA;
        lcd.setCursor(0, 3);
        lcd.print("                    ");
      }
      break;

    case DIGITO_1:
      if (isdigit(key)) {
        control_Actual = DIGITO_2;
        int n = encriptar(key - '0');
        codigo_Temp += n;
        lcd.setCursor(14, 3);
        lcd.print("**  ");
        break;
      }
      if (key == '#') {
        control_Actual = CAPTURA;
        codigo_Temp = "";
        lcd.setCursor(14, 3);
        lcd.print("    ");
      }
      break;

    case DIGITO_2:
      if (isdigit(key)) {
        control_Actual = DIGITO_3;
        int n = encriptar(key - '0');
        codigo_Temp += n;
        lcd.setCursor(14, 3);
        lcd.print("*** ");
        break;
      }
      if (key == '#') {
        control_Actual = DIGITO_1;
        codigo_Temp.remove(codigo_Temp.length() - 1);
        lcd.setCursor(14, 3);
        lcd.print("*  ");
      }
      break;

    case DIGITO_3:
      if (isdigit(key)) {
        control_Actual = DIGITO_4;
        int n = encriptar(key - '0');
        codigo_Temp += n;
        lcd.setCursor(14, 3);
        lcd.print("****");
        break;
      }
      if (key == '#') {
        control_Actual = DIGITO_2;
        codigo_Temp.remove(codigo_Temp.length() - 1);
        lcd.setCursor(14, 3);
        lcd.print("**  ");
      }
      break;

    case DIGITO_4:
      if (key == '*' && codigo_Temp.length() == 4) {
        control_Actual = ESPERA;
        actualizarCodigo(codigo_Temp);
        codigo_Temp = "";
        Serial.println("Codigo actualizado");
        tone(spk, 880);
        lcd.setCursor(0, 3);
        lcd.print("                    ");
        lcd.setCursor(1, 3);
        lcd.print("CODIGO ACTUALIZADO");
        delay(50);
        noTone(spk);
        lcd.setCursor(0, 3);
        lcd.print("                    ");
        delay(10);
        lcd.setCursor(1, 3);
        lcd.print("CODIGO ACTUALIZADO");
        lcd.setCursor(0, 3);
        delay(50);
        lcd.print("                    ");
        delay(10);
        tone(spk, 1232);
        lcd.setCursor(1, 3);
        lcd.print("CODIGO ACTUALIZADO");
        lcd.setCursor(0, 3);
        delay(50);
        noTone(spk);
        lcd.print("                    ");
        break;
      }
      if (key == '#') {
        control_Actual = DIGITO_3;
        codigo_Temp.remove(codigo_Temp.length() - 1);
        lcd.setCursor(14, 3);
        lcd.print("*** ");
      }
      break;

    case PREGUNTA:
      if (key == '*') {
        control_Actual = ALARMA_ACTIVADA;
        Serial.println("Alarma activada");
        lcd.setCursor(0, 2);
        lcd.print("                    ");
        alarma_Activada = true;
        tone(spk, 880);
        lcd.setCursor(3, 3);
        lcd.print("ALARMA ACTIVADA");
        delay(50);
        noTone(spk);
        lcd.setCursor(3, 3);
        lcd.print("                    ");
        delay(10);
        lcd.setCursor(3, 3);
        lcd.print("ALARMA ACTIVADA");
        lcd.setCursor(3, 3);
        delay(50);
        lcd.print("                    ");
        delay(10);
        tone(spk, 440);
        lcd.setCursor(3, 3);
        lcd.print("ALARMA ACTIVADA");
        lcd.setCursor(3, 3);
        delay(50);
        noTone(spk);
        lcd.print("                    ");

      } else {
        control_Actual = ESPERA;
        lcd.setCursor(2, 2);
        lcd.print("               ");
        lcd.setCursor(1, 3);
        lcd.print("                  ");
      }
      break;
  }
}

///////////////////////////////////////////////////////////////////////
//                                                                   //
//                      SETUP Y LOOP                                 //
//                                                                   //
///////////////////////////////////////////////////////////////////////
void setup() {
  pinMode(sensor_LDR, INPUT);
  pinMode(btn, INPUT);
  pinMode(sensor_PIR, INPUT);

  pinMode(spk, OUTPUT);
  pinMode(led, OUTPUT);

  Serial.begin(9600);
  dht.begin();
  lcd.begin(20, 4);
  lcd.print(" LFyA Ingenieria  ");
  lcd.setCursor(0, 1);
  lcd.print(" Fernando Franco  ");
  delay(1500);
  //borrarCodigo();
  //inicializando el codigo
  if (hayCodigoGuardado()) {
    Serial.print("Codigo encontrado en EEPROM: ");
    Serial.println(codigo);
  } else {
    Serial.println("No hay codigo un guardado, inicializando...");
    char defaultCode[5] = "0741";
    for (int i = 0; i < 5; i++) {
      EEPROM.write(i, defaultCode[i]);
    }
    strcpy(codigo, defaultCode);
    Serial.print("Codigo inicial: ");
    Serial.println(codigo);
  }
}

void loop() {
  //Leer y actualizar los datos de los sensores
  actualizarIlum();
  actualizarDHT();
  actualizarMovimiento();

  //mostrar los datos en pantalla
  actualizarLCD();

  //ejecucion de los automatas
  autAlarmaIncendio();
  autIluminacion();
  autControlAlarma();
  autAlarmaIntruso();

  //boton para activar o desactivar la alarma SOLO TEST
  if (digitalRead(btn) == HIGH) {
    alarma_Activada = !alarma_Activada;
    Serial.print("Alarma: ");
    Serial.println(alarma_Activada);
  }

  //hace sonar la alarma de intruso si el automata la activo
  actualizarAlarmaIntruso();
  delay(100);
}
