# Eilik Arcade RGB para ESP32

Consola arcade con Jarvis, un asistente robot que habla con voz de mayordomo, pregunta a qué quieres jugar y tiene 49 expresiones. Tiene cuatro juegos táctiles con tres niveles de dificultad. El ESP32 crea su propia red Wi-Fi y sirve la página. El iPad o el móvil es la pantalla, y la placa mueve un LED RGB, un buzzer y un botón físico. No necesita internet.

![Menú con la carita, los juegos y las emociones](docs/menu.png)

## Materiales

| Cantidad | Pieza |
|---|---|
| 1 | ESP32 clásico (NodeMCU-32S o DevKit V1) |
| 1 | LED RGB de 4 patas, cátodo común |
| 1 | Resistencia de 330 Ω (rojo) |
| 2 | Resistencias de 100 Ω (verde y azul) |
| 1 | Buzzer **pasivo** de 5 V |
| 1 | Transistor NPN MPS2222A |
| 2 | Resistencias de 1 kΩ (base y botón) |
| 1 | Resistencia de 10 kΩ (base a GND) |
| 1 | Diodo 1N4148 o 1N4007 |
| 1 | Botón arcade o pulsador |
| 1 | Condensador de 100 µF y otro de 100 nF |

## Conexiones

> Desconecta el USB antes de cablear. Todos los GND van unidos.

| GPIO | Va a | A través de |
|---|---|---|
| 25 | LED, pata roja | 330 Ω |
| 26 | LED, pata verde | 100 Ω |
| 27 | LED, pata azul | 100 Ω |
| 13 | Base del MPS2222A | 1 kΩ |
| 14 | Botón, y el otro lado del botón a GND | 1 kΩ |

### LED RGB

```text
GPIO 25 ──[330 Ω]── Rojo  ─┐
GPIO 26 ──[100 Ω]── Verde ─┼─ pata larga (cátodo común) ── GND
GPIO 27 ──[100 Ω]── Azul  ─┘
```

Con 330 Ω en los tres colores también funciona, pero domina el rojo. Si tu LED es de **ánodo común**, conecta la pata larga a 3.3 V y pon `LED_ANODO_COMUN = true`.

### Buzzer con transistor

```text
5 V (VIN) ──┬──── Buzzer (+)
            │     Buzzer (−) ──┬── Colector
            └──|◄|─────────────┘
              diodo: la banda hacia 5 V

GPIO 13 ──[1 kΩ]──┬── Base
                  └──[10 kΩ]── GND
                      Emisor ── GND
```

- El diodo absorbe el pico de tensión de los buzzers magnéticos. Los piezoeléctricos no lo necesitan.
- La resistencia de 10 kΩ evita ruidos durante el arranque.
- **Patas del MPS2222A**, con la cara plana hacia ti y las patas abajo: emisor, base, colector. El P2N2222A las tiene al revés, así que comprueba la hoja de datos del tuyo.

### Botón

```text
GPIO 14 ──[1 kΩ]── Botón ── GND
```

No hace falta otra resistencia: el programa activa la interna. La de 1 kΩ protege el pin, que emite pulsos al arrancar.

### Alimentación

Pon los condensadores de 100 µF y 100 nF entre 5 V y GND, cerca del ESP32. En el de 100 µF, la pata marcada con (−) va a GND. **Nunca conectes 5 V a un pin GPIO.**

## Cargar el programa

1. Descarga este repositorio con **Code → Download ZIP** y usa **Extraer todo**.
2. En Arduino IDE, abre **Archivo → Preferencias** y añade esta dirección en el gestor de tarjetas adicionales:

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

3. En **Herramientas → Placa → Gestor de tarjetas**, instala **esp32 by Espressif Systems**.
4. Abre `EilikArcade_Unico/EilikArcade_Unico.ino`. No hay que instalar librerías.
5. Busca `CLAVE_WIFI` y pon tu clave, de 8 caracteres o más. No la subas a GitHub.
6. Elige la placa **NodeMCU-32S** y tu puerto COM, y pulsa **Subir**.

Al arrancar, el LED muestra **rojo, verde y azul** y suena un pitido. Si es así, el cableado de salida está bien.

## Jugar

1. Conecta el iPad o el móvil a la red `Arcade_RGB_ESP32`.
2. Abre `http://192.168.4.1` en el navegador. Escribe `http://`, no `https://`.
3. En el iPad, **Compartir → Añadir a pantalla de inicio** la abre a pantalla completa.

### El asistente

Toca la pantalla para despertarlo. Te saluda, pregunta qué quieres jugar y sugiere una dificultad según cómo te haya ido. Puedes tocar una respuesta, pulsar el **botón físico** para aceptar la opción marcada con el punto rojo, o escribirle:

| Dile | Qué hace |
|---|---|
| «Simón difícil», «quiero jugar reflejos en fácil» | Empieza directamente |
| «algo de memoria», «en normal» | Pregunta lo que falta |
| «sorpréndeme», «otra vez» | Elige por ti o repite la última partida |
| «¿cómo se juega Simón?», «mis récords» | Te lo explica o te los dice |
| «me llamo Ana» | Recuerda tu nombre |
| «baila», «cuéntame un chiste», «¿qué hora es?» | Charla contigo |
| «pon cara de mareado» | Muestra cualquiera de las 49 expresiones |
| «cambia de voz» | Prueba otra voz del aparato |
| «silencio», «habla» | Apaga o enciende la voz |

**Para hablarle**, toca el cuadro de texto y usa el micrófono del teclado del iPad. El navegador no permite que una página `http://`, como la del ESP32, use el micrófono directamente. La voz del robot sale por el iPad, así que revisa que no esté en silencio.

**La voz** es una de las que ya tiene instaladas el iPad: Jarvis elige una masculina en español y la baja de tono. Para que suene más natural, descarga una mejorada en **Ajustes → Accesibilidad → Contenido leído → Voces → Español**, si tu iPad la ofrece, y pulsa **Cambiar voz**.

**Las expresiones** se combinan con ojos y bocas en la tabla `CATALOGO` de la página. En los juegos aparece una al azar de cada emoción, y el LED y el buzzer acompañan a ocho emociones principales.

El nombre y los récords se guardan solo en ese navegador.

### Los juegos

| | Fácil | Normal | Difícil |
|---|---|---|---|
| **Pulso táctil** | 3 pistas anchas | 4 pistas, 20 s por pista, una bola roja móvil | 5 pistas estrechas, 12 s, dos bolas |
| **Simón dice** | 5 rondas | 8 rondas, 6 s por toque | 10 rondas rápidas, 3 s por toque, rondas 4 y 8 al revés |
| **Reflejos 30 s** | 25 puntos, 3 superbombas | 45 puntos, 2 superbombas | 70 puntos, 12 celdas, 1 superbomba |
| **Ping-pong** | 3 goles, 3 turbos | 4 goles, 2 turbos | 5 goles, robot rápido, 1 turbo |

- **Pulso táctil:** lleva el dedo de INICIO a META sin salirte. Cada estrella suma 50 puntos.
- **Simón dice:** repite la secuencia. Si fallas, se repite la misma.
- **Reflejos:** 5 aciertos seguidos duplican los puntos y 10 los triplican. 🌟 vale 5, ⏰ da 3 segundos y 💣 quita una vida.
- **Ping-pong:** juegas contra el robot. Desliza el dedo arriba y abajo para mover la paleta azul. Si golpeas con el borde, la pelota sale más inclinada.
- **Botón físico durante la partida:** en Reflejos lanza la superbomba, que recoge todo y elimina las bombas. En Ping-pong carga un golpe turbo. En los otros dos reinicia.

Tienes 3 vidas, y el LED cambia de verde a naranja y a rojo al perderlas.

**Sin placa:** abre `web/index.html` en un navegador. Funciona en modo demo, con LED, sonido y botón simulados.

## Personalizar

Todo está en el `.ino`:

| Qué | Dónde |
|---|---|
| Nombre y clave del Wi-Fi | `NOMBRE_RED_WIFI`, `CLAVE_WIFI` |
| Pines | `PIN_ROJO`, `PIN_VERDE`, `PIN_AZUL`, `PIN_BUZZER`, `PIN_BOTON_ARCADE` |
| Equilibrio de color del LED | `GANANCIA_R`, `GANANCIA_G`, `GANANCIA_B` (0 a 255) |
| Color y melodía de cada emoción | tabla `EMOCIONES` |
| Dificultad de cada juego | tablas `NIVEL_LAB`, `NIVEL_SIMON`, `NIVEL_REF` y `NIVEL_PONG` de la página |

La página está en `web/index.html` y también copiada dentro del `.ino`. Cambia `web/index.html` y ejecuta `python web/incluir.py` para pasarla al `.ino`.

## Problemas frecuentes

| Síntoma | Solución |
|---|---|
| No aparece el puerto COM | Instala el controlador CP2102 (o CH340, según tu placa) y prueba otro cable USB: algunos solo cargan |
| Se queda en `Connecting...` al subir | Mantén pulsado **BOOT** hasta que empiece la carga |
| La placa se reinicia sola | Añade los condensadores y usa otro cable o puerto USB |
| El LED no enciende o sale con colores invertidos | Revisa si es de ánodo común y ajusta `LED_ANODO_COMUN` |
| Los colores se ven muy rojos | Usa 100 Ω en verde y azul, o baja `GANANCIA_R` a 140 |
| El buzzer no suena | Comprueba que sea pasivo y el orden de patas del transistor |
| La página no abre | Confirma que sigues en la red del ESP32 y usa `http://192.168.4.1` |
| El robot no habla | Toca la pantalla una vez, revisa que ponga «Voz: sí» y sube el volumen del iPad |
| Pone «Reconectando…» | Acércate a la placa; se recupera sola |

## Estado de las pruebas

- El programa compila para NodeMCU-32S con el núcleo ESP32 2.0.17.
- Los juegos, el asistente y las emociones pasan pruebas automáticas con un ESP32 simulado.
- **Falta confirmarlo en una placa y un iPad reales**, incluida la voz.

Para repetir las pruebas hacen falta Node.js y Playwright:

```bash
npm install --no-save playwright
```

```bash
npx playwright install chromium
```

```bash
node pruebas/prueba_web.js capturas
```

```bash
node pruebas/equilibrio_pong.js
```

`equilibrio_pong.js` mide cuánto se gana al ping-pong en cada dificultad y no necesita Playwright. `prueba_web.js` guarda las imágenes en la carpeta `capturas`.

---

Proyecto personal inspirado en el robot Eilik, sin relación con su fabricante.
