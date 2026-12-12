# Casa inteligente con ESP32

Maqueta de domótica que permite controlar la iluminación y la puerta del garaje desde el navegador de un celular. También valida tarjetas RFID en la entrada y detecta, mediante vibración, si el motor que simula la lavadora está funcionando.

## Funcionamiento

| Módulo | Comportamiento |
| --- | --- |
| Iluminación | El panel permite encender y apagar por separado los focos de la entrada, la sala y el garaje. |
| Garaje | Un servomotor abre y cierra la puerta. El foco se enciende durante el recorrido y se apaga tres segundos después de llegar a la posición indicada. También puede controlarse manualmente. |
| Entrada RFID | El RC522 compara el UID completo de la tarjeta con el UID autorizado. Si coincide, enciende el LED de entrada. Si la tarjeta se lee y el UID es distinto, lo apaga. El panel abierto muestra el resultado y el número de lectura. |
| Lavadora | Un interruptor físico enciende y apaga el motor de 5 V. El MPU-6050 mide la vibración y el panel muestra «Funcionando» o «En reposo», según el umbral configurado. |

Al volver a presentar la misma tarjeta después de retirarla, el contador permite reconocer una nueva lectura aunque el resultado sea igual. Los avisos aparecen dentro del panel web. El sensor de temperatura quedó pendiente de integración.

## Red local

Al encenderse, el ESP32 crea la red Wi-Fi **Casa-ESP32** en modo punto de acceso y aloja el servidor web. El celular funciona como cliente y abre el panel en **http://192.168.4.1**. La comunicación es local y puede funcionar sin internet.

| Solicitud HTTP | Función |
| --- | --- |
| `GET /` | Abre el panel de control. |
| `GET /estado` | Devuelve en JSON el estado de los focos, la puerta, la última lectura RFID y la vibración. |
| `POST /control` | Envía un comando del panel al ESP32. |

El panel consulta el estado aproximadamente cada 600 ms, más el tiempo de respuesta del ESP32. Los sensores y actuadores se conectan por cable al microcontrolador.

## Componentes y conexiones

Se utilizó un **ESP32 Dev Module**, un servomotor, un lector RFID **RC522** con tarjetas compatibles, un acelerómetro **MPU-6050**, tres LEDs con sus resistencias, un motor de **5 V** con interruptor y una fuente externa de **5 V**.

| Componente | Señal | ESP32 |
| --- | --- | --- |
| Servomotor | Señal de control | GPIO 25 |
| LED del garaje | Salida digital | GPIO 13 |
| LED de la entrada | Salida digital | GPIO 33 |
| LED de la sala | Salida digital | GPIO 32 |
| RC522 | SDA / SS | GPIO 5 |
| RC522 | SCK | GPIO 18 |
| RC522 | MOSI | GPIO 23 |
| RC522 | MISO | GPIO 19 |
| RC522 | RST | GPIO 27 |
| MPU-6050 | SDA | GPIO 21 |
| MPU-6050 | SCL | GPIO 22 |

El RC522 y el MPU-6050 usan **3.3 V** en este montaje. El servo usa **5 V externos** y comparte tierra con el ESP32. El motor se alimenta desde la fuente externa mediante su interruptor. Cada LED lleva una resistencia en serie.

## Instalación y prueba

1. Abre [el sketch](CasaInteligente/CasaInteligente.ino) en Arduino IDE. Mantén el archivo dentro de una carpeta llamada `CasaInteligente`.
2. Selecciona **ESP32 Dev Module** e instala las bibliotecas **ESP32Servo** y **MFRC522**. El paquete Arduino para ESP32 incluye `WiFi`, `WebServer`, `SPI` y `Wire`.
3. Configura `UID_AUTORIZADO` con el identificador de tu tarjeta de prueba y revisa el nombre y la contraseña de la red en `WiFi.softAP()`.
4. Carga el programa y abre el **Monitor Serie a 115200 baudios**. El ESP32 imprime la dirección del panel al arrancar.
5. Conecta el celular a **Casa-ESP32** con la contraseña configurada. Si el teléfono indica que la red no tiene internet, elige permanecer conectado y abre la dirección del panel en el navegador.
6. Prueba los tres focos, abre y cierra el garaje, acerca una tarjeta autorizada y otra rechazada, y enciende el motor con su interruptor para observar el cambio de estado de la lavadora.

El sketch usa **75° para abrir** y **160° para cerrar**. Si cambia el montaje del servo, ajusta `ABIERTO` y `CERRADO` según el recorrido de la puerta. Para calibrar la lavadora, compara la vibración con el motor apagado y encendido, y ajusta `UMBRAL_VIBRACION` entre ambos rangos si se distinguen.

## Comandos por USB

Configura el Monitor Serie a **115200 baudios** y selecciona **Nueva línea**. Envía los comandos en minúsculas.

| Comandos | Acción |
| --- | --- |
| `abrir`, `cerrar` | Mueven la puerta del garaje. |
| `garaje on`, `garaje off` | Controlan el foco del garaje. |
| `entrada on`, `entrada off` | Controlan el foco de la entrada. |
| `sala on`, `sala off` | Controlan el foco de la sala. |
| `estado` | Muestra el estado de la lavadora y la vibración medida. |
