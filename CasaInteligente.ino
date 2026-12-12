#include <Arduino.h>
#include <ESP32Servo.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>
#include <string.h>

const int PIN_SERVO = 25;
const int PIN_GARAJE = 13;
const int PIN_ENTRADA = 33;
const int PIN_SALA = 32;
const int PIN_SS = 5;
const int PIN_RST = 27;

const int ABIERTO = 75;
const int CERRADO = 160;
const unsigned long PASO_MS = 20;
const unsigned long FOCO_MS = 3000;
const byte UID_AUTORIZADO[] = {0xA1, 0x9D, 0x15, 0xA4};
const uint8_t MPU = 0x68;
const float UMBRAL_VIBRACION = 0.5f;
const int MUESTRAS = 80;

Servo garaje;
MFRC522 rfid(PIN_SS, PIN_RST);
WebServer servidor(80);
bool wifiActivo = false;

int angulo = CERRADO;
int destino = CERRADO;
unsigned long ultimoPaso = 0;
unsigned long finMovimiento = 0;
bool apagadoAutomatico = false;

unsigned long numeroAcceso = 0;
bool accesoPermitido = false;

bool mpuListo = false;
bool muestraAnterior = false;
bool medicionValida = false;
bool lavadoraActiva = false;
float anterior[3] = {};
float sumaCuadrados = 0;
float vibracion = 0;
int muestras = 0;
unsigned long ultimoMuestreo = 0;

char comandoSerie[24];
size_t longitudSerie = 0;
bool serieDesbordada = false;

const char PANEL[] PROGMEM = R"HTML(
<!doctype html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#142d26">
<title>Casa inteligente</title>
<style>
:root{color-scheme:light;--fondo:#edf0e9;--tinta:#18342b;--suave:#55665e;--borde:#dbe3d8;--verde:#235b46}
*{box-sizing:border-box}
body{margin:0;background:var(--fondo);color:var(--tinta);font:16px/1.45 system-ui,sans-serif}
header{background:#142d26;color:#faf8ee;border-bottom:4px solid #c9ac72;padding:24px 18px}
.wrap{max-width:720px;margin:auto}
main{padding:16px 14px 32px}
.row{display:flex;align-items:center;justify-content:space-between;gap:9px;flex-wrap:wrap}
h1,h2,p{margin:0}
h1{font:700 clamp(29px,7vw,43px)/1.05 Georgia,serif}
h2{font-size:1.08rem}
.card{background:#fffdf7;border:1px solid var(--borde);border-radius:18px;padding:16px;margin-bottom:12px;box-shadow:0 3px 10px #142d260a}
.pill{font-size:.79rem;font-weight:700;border-radius:999px;background:#e9eee5;padding:5px 10px}
header .pill{background:#2a4b3d;color:#fff}
.pill[data-on="true"]{background:#d9efdf}
.access{margin-top:12px;padding:12px 14px;border-radius:10px;border-left:5px solid #728476;background:#ecf0e9}
.access strong,.access span{display:block}
.access strong{font-size:1.2rem}
.access[data-result="permitido"],.toast[data-result="permitido"]{background:#dff2e5;color:#174a2b;border-color:#32744a}
.access[data-result="denegado"],.toast[data-result="denegado"]{background:#fbe8e0;color:#782e1e;border-color:#ad4933}
.small{font-size:.88rem;color:var(--suave)}
.buttons{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:10px}
button{min-height:46px;padding:8px;border:1px solid #d1dcd2;border-radius:10px;background:#f0f3ed;color:var(--tinta);font:650 .94rem system-ui,sans-serif;cursor:pointer}
button:first-child{background:var(--verde);border-color:var(--verde);color:white}
button:focus-visible{outline:3px solid #b88b36;outline-offset:2px}
.sub{margin-top:13px;padding-top:12px;border-top:1px solid var(--borde)}
.toast{position:fixed;z-index:1;bottom:max(14px,env(safe-area-inset-bottom));left:50%;transform:translateX(-50%);width:min(92vw,480px);border:1px solid;border-left-width:5px;border-radius:12px;padding:14px;box-shadow:0 8px 24px #17271c35;font-weight:700}
#aviso{min-height:1.4em}
@media(min-width:620px){.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px;align-items:start}.grid .card{margin-bottom:0}}
</style>
</head>
<body>
<header><div class="wrap row"><h1>Casa inteligente</h1><span id="conexion" class="pill">Conectando</span></div></header>
<main class="wrap">
  <section class="card">
    <div class="row"><h2>Acceso a la casa</h2><span id="entrada" class="pill">Foco: —</span></div>
    <div id="acceso" class="access">
      <strong id="resultado">Esperando tarjeta</strong>
      <span id="lectura">Todavía no hay lecturas.</span>
    </div>
    <div class="buttons">
      <button data-cmd="entrada on">Encender foco</button>
      <button data-cmd="entrada off">Apagar foco</button>
    </div>
  </section>
  <div class="grid">
    <section class="card">
      <div class="row"><h2>Garaje</h2><span id="puerta" class="pill">—</span></div>
      <div class="buttons">
        <button data-cmd="abrir">Abrir puerta</button>
        <button data-cmd="cerrar">Cerrar puerta</button>
      </div>
      <div class="sub">
        <span id="garaje" class="pill">Foco: —</span>
        <div class="buttons">
          <button data-cmd="garaje on">Encender foco</button>
          <button data-cmd="garaje off">Apagar foco</button>
        </div>
      </div>
    </section>
    <div>
      <section class="card">
        <div class="row"><h2>Sala</h2><span id="sala" class="pill">Foco: —</span></div>
        <div class="buttons">
          <button data-cmd="sala on">Encender foco</button>
          <button data-cmd="sala off">Apagar foco</button>
        </div>
      </section>
      <section class="card" style="margin-top:12px">
        <div class="row"><h2>Lavadora</h2><span id="lavadora" class="pill">—</span></div>
        <p id="vibracion" class="small"></p>
      </section>
    </div>
  </div>
  <p id="aviso" class="small" role="status"></p>
</main>
<div id="avisoAcceso" class="toast" role="status" aria-live="polite" hidden></div>
<script>
const el = id => document.getElementById(id);
let ultimaLectura = null;
let temporizadorAviso;
let versionConsulta = 0;

function mostrarAcceso(datos) {
  const numero = datos.numeroAcceso;
  if (numero === ultimaLectura) return;

  const nueva = ultimaLectura !== null && numero > ultimaLectura;
  ultimaLectura = numero;
  const resultado = datos.permitido ? 'Acceso permitido' : 'Acceso denegado';
  const estilo = datos.permitido ? 'permitido' : 'denegado';

  el('acceso').dataset.result = numero ? estilo : '';
  el('resultado').textContent = numero ? resultado : 'Esperando tarjeta';
  el('lectura').textContent = numero ? 'Lectura n.º ' + numero : 'Todavía no hay lecturas.';

  const aviso = el('avisoAcceso');
  if (numero === 0) aviso.hidden = true;
  if (nueva) {
    aviso.dataset.result = estilo;
    aviso.textContent = resultado + ' · lectura n.º ' + numero;
    aviso.hidden = false;
    clearTimeout(temporizadorAviso);
    temporizadorAviso = setTimeout(() => { aviso.hidden = true; }, 4500);
  }
}

async function consultar() {
  const version = ++versionConsulta;
  try {
    const respuesta = await fetch('/estado', {cache: 'no-store'});
    if (!respuesta.ok) throw new Error();
    const datos = await respuesta.json();
    if (version !== versionConsulta) return;

    el('conexion').textContent = 'En línea';
    el('puerta').textContent = datos.puerta;
    for (const foco of ['entrada', 'garaje', 'sala']) {
      el(foco).textContent = datos[foco] ? 'Foco encendido' : 'Foco apagado';
      el(foco).dataset.on = datos[foco];
    }
    mostrarAcceso(datos);
    el('lavadora').textContent = datos.lavadora;
    el('vibracion').textContent = datos.vibracion === null
      ? '' : 'Vibración: ' + datos.vibracion.toFixed(3) + ' m/s²';
  } catch {
    if (version === versionConsulta) el('conexion').textContent = 'Sin conexión';
  }
}

async function ejecutar(comando) {
  try {
    const respuesta = await fetch('/control', {
      method: 'POST',
      body: new URLSearchParams({comando})
    });
    if (!respuesta.ok) throw new Error();
    el('aviso').textContent = 'Comando enviado.';
    await consultar();
  } catch {
    el('aviso').textContent = 'No se pudo enviar el comando.';
  }
}

document.querySelectorAll('[data-cmd]').forEach(boton => {
  boton.addEventListener('click', () => ejecutar(boton.dataset.cmd));
});

async function actualizar() {
  await consultar();
  setTimeout(actualizar, 600);
}
actualizar();
</script>
</body>
</html>
)HTML";

void iniciarMovimiento(int nuevoDestino) {
  if (nuevoDestino == destino) return;
  destino = nuevoDestino;
  ultimoPaso = millis();
  finMovimiento = ultimoPaso;
  digitalWrite(PIN_GARAJE, HIGH);
  apagadoAutomatico = true;
}

void actualizarGaraje() {
  const unsigned long ahora = millis();
  if (angulo != destino) {
    if (ahora - ultimoPaso < PASO_MS) return;
    ultimoPaso = ahora;
    angulo += (destino > angulo) ? 1 : -1;
    garaje.write(angulo);
    if (angulo == destino) {
      finMovimiento = ahora;
      Serial.println(angulo == ABIERTO ? "Garaje abierto." : "Garaje cerrado.");
    }
  } else if (apagadoAutomatico && ahora - finMovimiento >= FOCO_MS) {
    digitalWrite(PIN_GARAJE, LOW);
    apagadoAutomatico = false;
  }
}

void revisarRFID() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
  accesoPermitido = rfid.uid.size == sizeof(UID_AUTORIZADO) &&
                    memcmp(rfid.uid.uidByte, UID_AUTORIZADO, sizeof(UID_AUTORIZADO)) == 0;
  numeroAcceso++;
  digitalWrite(PIN_ENTRADA, accesoPermitido ? HIGH : LOW);
  Serial.printf("Lectura %lu: %s\n", numeroAcceso,
                accesoPermitido ? "ACCESO PERMITIDO" : "ACCESO DENEGADO");
  rfid.PICC_HaltA();
}

bool escribirMPU(uint8_t registro, uint8_t valor) {
  Wire.beginTransmission(MPU);
  Wire.write(registro);
  Wire.write(valor);
  return Wire.endTransmission() == 0;
}

bool leerAceleracion(float ejes[3]) {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(MPU, uint8_t(6), true) != 6) return false;

  for (int i = 0; i < 3; i++) {
    const uint16_t alto = Wire.read();
    const uint16_t bajo = Wire.read();
    const int16_t valor = static_cast<int16_t>((alto << 8) | bajo);
    ejes[i] = valor * (9.80665f / 16384.0f);
  }
  return true;
}

const char* estadoLavadora() {
  if (!medicionValida) return "Sin medicion";
  return lavadoraActiva ? "Funcionando" : "En reposo";
}

void imprimirLavadora() {
  if (medicionValida) {
    Serial.printf("Lavadora: %s | Vibracion: %.3f m/s2\n", estadoLavadora(), vibracion);
  } else {
    Serial.println("Lavadora: sin medicion disponible.");
  }
}

void actualizarLavadora() {
  const unsigned long ahora = millis();
  if (!mpuListo || ahora - ultimoMuestreo < 10) return;
  ultimoMuestreo = ahora;

  float ejes[3];
  if (!leerAceleracion(ejes)) {
    muestraAnterior = false;
    medicionValida = false;
    sumaCuadrados = 0;
    muestras = 0;
    return;
  }

  if (muestraAnterior) {
    for (int i = 0; i < 3; i++) {
      const float cambio = ejes[i] - anterior[i];
      sumaCuadrados += cambio * cambio;
    }
    muestras++;
  }
  memcpy(anterior, ejes, sizeof(anterior));
  muestraAnterior = true;
  if (muestras < MUESTRAS) return;

  vibracion = sqrtf(sumaCuadrados / muestras);
  const bool nuevoEstado = vibracion >= UMBRAL_VIBRACION;
  const bool cambio = !medicionValida || nuevoEstado != lavadoraActiva;
  lavadoraActiva = nuevoEstado;
  medicionValida = true;
  sumaCuadrados = 0;
  muestras = 0;
  if (cambio) imprimirLavadora();
}

bool ejecutarControl(const char* orden) {
  if (strcmp(orden, "abrir") == 0) {
    iniciarMovimiento(ABIERTO);
    return true;
  }
  if (strcmp(orden, "cerrar") == 0) {
    iniciarMovimiento(CERRADO);
    return true;
  }

  int pin;
  const char* accion;
  if (strncmp(orden, "sala ", 5) == 0) {
    pin = PIN_SALA;
    accion = orden + 5;
  } else if (strncmp(orden, "entrada ", 8) == 0) {
    pin = PIN_ENTRADA;
    accion = orden + 8;
  } else if (strncmp(orden, "garaje ", 7) == 0) {
    pin = PIN_GARAJE;
    accion = orden + 7;
  } else {
    return false;
  }

  const bool encender = strcmp(accion, "on") == 0;
  if (!encender && strcmp(accion, "off") != 0) return false;
  if (pin == PIN_GARAJE) apagadoAutomatico = false;
  digitalWrite(pin, encender ? HIGH : LOW);
  Serial.printf("Comando: %s\n", orden);
  return true;
}

void leerSerie() {
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == '\r') continue;

    if (c == '\n') {
      if (serieDesbordada) {
        Serial.println("Comando demasiado largo.");
      } else if (longitudSerie > 0) {
        comandoSerie[longitudSerie] = '\0';
        if (strcmp(comandoSerie, "estado") == 0) {
          imprimirLavadora();
        } else if (!ejecutarControl(comandoSerie)) {
          Serial.println("Usa abrir, cerrar, estado o sala/entrada/garaje on/off.");
        }
      }
      longitudSerie = 0;
      serieDesbordada = false;
    } else if (longitudSerie < sizeof(comandoSerie) - 1) {
      comandoSerie[longitudSerie++] = c;
    } else {
      serieDesbordada = true;
    }
  }
}

const char* booleanoJSON(bool valor) {
  return valor ? "true" : "false";
}

void enviarEstado() {
  const char* puerta = angulo == ABIERTO ? "Abierta" : "Cerrada";
  if (angulo != destino) puerta = destino == ABIERTO ? "Abriendo" : "Cerrando";

  String json = "{\"puerta\":\"";
  json += puerta;
  json += "\",\"garaje\":";
  json += booleanoJSON(digitalRead(PIN_GARAJE) == HIGH);
  json += ",\"entrada\":";
  json += booleanoJSON(digitalRead(PIN_ENTRADA) == HIGH);
  json += ",\"sala\":";
  json += booleanoJSON(digitalRead(PIN_SALA) == HIGH);
  json += ",\"numeroAcceso\":";
  json += String(numeroAcceso);
  json += ",\"permitido\":";
  json += booleanoJSON(accesoPermitido);
  json += ",\"lavadora\":\"";
  json += estadoLavadora();
  json += "\",\"vibracion\":";
  json += medicionValida ? String(vibracion, 3) : String("null");
  json += "}";

  servidor.sendHeader("Cache-Control", "no-store");
  servidor.send(200, "application/json; charset=utf-8", json);
}

void iniciarWiFi() {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP("Casa-ESP32", "Maqueta2026")) {
    Serial.println("No se pudo iniciar Wi-Fi.");
    return;
  }

  servidor.on("/", HTTP_GET, []() {
    servidor.sendHeader("Cache-Control", "no-store");
    servidor.send_P(200, "text/html; charset=utf-8", PANEL);
  });
  servidor.on("/estado", HTTP_GET, enviarEstado);
  servidor.on("/control", HTTP_POST, []() {
    const String orden = servidor.arg("comando");
    if (ejecutarControl(orden.c_str())) {
      servidor.send(204, "text/plain", "");
    } else {
      servidor.send(400, "text/plain", "Comando invalido.");
    }
  });
  servidor.begin();
  wifiActivo = true;
  Serial.print("Panel: http://");
  Serial.println(WiFi.softAPIP());
}

void setup() {
  Serial.begin(115200);
  const int pinesFocos[] = {PIN_GARAJE, PIN_ENTRADA, PIN_SALA};
  for (const int pin : pinesFocos) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  garaje.attach(PIN_SERVO);
  garaje.write(CERRADO);

  SPI.begin(18, 19, 23, PIN_SS);
  rfid.PCD_Init();

  Wire.begin(21, 22);
  if (escribirMPU(0x6B, 0x00)) {
    delay(100);
    mpuListo = escribirMPU(0x1C, 0x00);
  }
  if (!mpuListo) Serial.println("MPU-6050 sin respuesta.");

  iniciarWiFi();
}

void loop() {
  leerSerie();
  actualizarGaraje();
  revisarRFID();
  actualizarLavadora();
  if (wifiActivo) servidor.handleClient();
}
