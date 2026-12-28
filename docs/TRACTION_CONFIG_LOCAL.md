# Configuración local del modo de tracción
Candidata 26.12.028, base 4efddca626578fb892ace5e5c742026f42b15d1e. No liberada.

| Perfil de compilación | Valor | Comportamiento |
|---|---:|---|
| DUMMY | 0 | Simulación sin XpressNet, predeterminado |
| XPRESSNET | 1 | Comportamiento fijo existente, requiere biblioteca |
| CONFIGURABLE | 2 | Selección local y persistencia; incluye ambos backends y requiere XpressNet |

Configurar el perfil en `traction_config.h` o mediante `-DTRACTION_BACKEND_SELECTED=2`.
CONFIGURABLE requiere disponer del encoder físico y compilar con `ENCODER_HARDWARE_PRESENT=1`; si no está presente, inicia **DEMO** incluso si había preferencia real. La EEPROM del Mega usa bytes 16..19, separados de los 0..1 del número de serie. Registro inválido/virgen → DEMO. No hay escritura automática en el arranque.

## Flujo y límites
- En CONFIGURABLE, antes de inicializar backend o enlace Serial3, se muestra la ventana de arranque de cinco segundos. **Desenergizar físicamente la vía desde la central externa antes de entrar al menú o reiniciar.** El Gateway esclavo XpressNet no tiene corte físico propio ni puede certificar que una vía externa esté sin energía.
- Pulsar encoder, izquierda DEMO/derecha XpressNet, pulsar para revisar, pulsar otra vez para guardar. Una rotación simultánea nunca confirma.
- Tras guardar, la pantalla muestra próximo arranque y espera reinicio manual. No se inicia backend ni se atienden comandos LAN durante el menú. Un tiempo agotado de selección vuelve a DEMO para esa sesión; error EEPROM queda bloqueado hasta reinicio.
- En el siguiente arranque, sin entrar al menú, arranca el modo válido guardado; no se manda orden de activación de vía como efecto de seleccionar o guardar.
- No hay cambio caliente ni endpoint web nuevo. Los perfiles fijos no esperan menú. El encoder físico original estaba deshabilitado: no se afirma disponibilidad del menú en hardware actual.
- La seta no se convierte en navegación. Mientras no existe backend iniciado, su señal cancela la selección a DEMO (no puede parar una vía externa desconectada); la seguridad física depende de la central y su corte independiente. En funcionamiento normal mantiene el camino existente.

## Cabecera TFT
Tres indicadores con texto y contorno, no dependientes solo del color: WIFI/AP/RED ?, STOP/RUN/VIA ?, DEMO/XPRESS/MODO ?. Se redibuja solo el chip que cambia. STOP incluye vía cortada, stop, corto o programación. Para DEMO se refleja el modelo simulado; XpressNet muestra estado del último callback del bus, nunca solo por haber enviado un comando; invalida al enviar cambio de potencia/stop y tras 30 s sin confirmación. No hay medición física ni garantía de liveness. WIFI/AP se basa en NET_INFO de ESP existente con modo válido e IP no nula; puede representar último informe, no monitor continuo de enlace. Con datos ausentes/degradados muestra RED ?. MODO ? hasta que se inicializa de verdad el backend; próximo modo aparece únicamente en log.

## Pruebas reproducibles offline
```sh
for i in 0 1 2; do
  c++ -std=c++17 -Wall -Wextra -Werror -DTRACTION_BACKEND_SELECTED=$i -Itest/native -Isrc/mega_z21 test/native/test_selector.cpp src/mega_z21/display/display_status_panel.cpp -o /tmp/gateway-selector-$i
  /tmp/gateway-selector-$i
done
```
GCC 14.2: 3/3 variantes nativas con EEPROM simulada, selección, interrupción de escritura en cinco puntos, checksum/datos dañados, expiración/rollover, bloqueo tras guardar y error, estados UI y render simulado con redibujo selectivo en 320/480 px.

Sin compilación completa de firmware AVR ni librerías XpressNet/Encoder/MCUFRIEND disponibles en este entorno. El doble de TFT no es test físico. Antes de integrar: compilar los tres perfiles completos con dependencias verificadas y revisar informe de SRAM del Mega en CONFIGURABLE (ambos objetos de backend están presentes), ensamblaje/periferia y tiempo de arranque en banco sin tracción. Los tests no conectan hardware, red, ni cambian credenciales. Main intacta.
