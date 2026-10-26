# Casa Halloween: dos plantas de 13 LED

[English version](README.en.md) · Español

Para cargar la interfaz en inglés, selecciona el entorno **esp32dev_en** de PlatformIO y pulsa Upload. El entorno **esp32dev** mantiene la interfaz en español. Ambos comparten los ajustes guardados.

Firmware PlatformIO para ESP32 clasico WROOM-32, con una pagina local incluida.

## Fotos de la maqueta

![Vista general de la casa de Halloween iluminada](casa-halloween-vista-general.jpeg)

![Detalle del caldero, los faroles y la calabaza iluminados](casa-halloween-detalle.jpeg)

## Cargar y abrir

1. Abre esta carpeta en VS Code con PlatformIO IDE.
2. Carga con PlatformIO: Upload. No hace falta cargar un sistema de archivos.
3. Conecta el movil al Wi-Fi Casa-Halloween. Clave: calabaza123.
4. Mantente conectado aunque la red no tenga Internet.
5. Abre http://192.168.4.1 para jugar. El setup esta en http://192.168.4.1/setup.

## Orden fisico (numeracion desde 1)

### PL9823, GPIO23

GPIO23 -> 330 ohmios -> DIN pocion -> fuego -> farol 1 -> farol 2 -> calabaza.
Entre elementos, conectar DOUT del anterior a DIN del siguiente.

| Puesto | Elemento | Efecto inicial |
| --- | --- | --- |
| 1 | Dentro del caldero | Pocion verde con respiracion suave |
| 2 | Bajo el caldero | Fuego rojo/naranja con subidas y bajadas |
| 3 | Farol 1 | Vela amarillenta con variaciones hacia blanco calido |
| 4 | Farol 2 | Otra vela, con parpadeo independiente |
| 5 | Calabaza, ojos y boca | Azul con pulso suave |

Los puestos 6 a 10 se mantienen apagados. Un LED ilumina el interior de la calabaza.
Cada elemento tiene interruptor, efecto, color base y brillo. Ademas hay un
interruptor y un brillo general para los PL. Los dos brillos se multiplican.
En los efectos de vela, fuego y pocion, el color base se mezcla con otros tonos.
Para ver exactamente el color elegido, seleccionar Luz fija.

### WS2812, GPIO19

GPIO19 -> 330 ohmios -> DIN de la tira, respetando sus flechas.
No conectar esta tira al DOUT de los PL: son salidas independientes.

| Tramo de tira | Zona | Grupos iniciales |
| --- | --- | --- |
| 1 a 13 | Primera planta (la inferior) | 1-3, 4-6, 9-11, 12-13 |
| 14 a 26 | Segunda planta | 14, 16-17, 19-20, 21-22 |

Si divides la tira fisicamente, unir DOUT del tramo anterior con DIN del siguiente,
y llevar +5 V y GND a todos los tramos. Los grupos nunca cruzan de una planta a otra.
Desactivar una planta conserva su espacio fisico: no desplaza las siguientes.
Si cambias las cantidades, la pagina muestra los nuevos rangos de LED.

## Programas de ventanas

1. Luz fija: todas las zonas habilitadas, cada una con su color.
2. Ventanas secuenciales: un grupo recorre la primera planta y la segunda.
3. Plantas alternas: primera planta, despues segunda planta.
4. Abajo hacia arriba: una planta completa a la vez, primera -> segunda.
5. Arriba hacia abajo: segunda -> primera.
6. Subida y bajada: primera -> segunda -> primera...
7. Ventanas aleatorias: un grupo aleatorio por paso, sin repetir el mismo consecutivamente.
8. Grupos simultaneos: un grupo avanza en cada planta al mismo tiempo.
9. Grupos alternando entre plantas: primera -> segunda, avanzando el grupo en cada vuelta.

Ajustes: interruptor de tira y por planta, brillo de tira, color por planta,
mapa fijo de ventanas, tiempo por paso (150 a 5000 ms), y cambio de colores.
El cambio de colores rota los dos tonos elegidos cada tres pasos.
Sin cambio de colores, cada planta mantiene su tono propio.
Las plantas con cero LED se omiten. Maximo de software: 300 WS2812 en total.
La distribucion propuesta 13+13 y brillo moderado se activa al cargar esta version
por primera vez. La capacidad real depende de la fuente y el cableado.

## Control y guardado

- Probar ajustes: aplica toda la escena sin escribir en la memoria permanente.
- Aplicar y guardar: guarda una instantanea de la escena; se restaura al encender.
- Apagar todo ahora: apaga inmediatamente y conserva la configuracion aplicada.
  Este boton descarta cambios que estuviesen sin aplicar en el formulario.
  Para volver a encender, activa Iluminacion general y pulsa Probar ajustes.
- Recuperar la escena propuesta: recupera y aplica los valores de este documento.
  No los guarda hasta pulsar Aplicar y guardar.

Esta version usa el perfil scene5. Los perfiles scene4 y scene3 anteriores se
convierten al nuevo orden de PL: pocion, fuego, farol 1, farol 2, calabaza.
Se conserva el color, brillo, efecto e interruptor de cada elemento. El perfil
scene3 tambien se adapta a las dos plantas de 13 LED. Guarda desde la web
para conservar el perfil actualizado.

## Alimentacion

Todos los VDD/+5V de LED y tira van a una fuente regulada de 5 V.
Todos los GND van al negativo de esa fuente y al GND del ESP32.
Alimenta las luces desde la fuente, no desde los pines del ESP32.
ESP32 por USB; no conectar el positivo externo al USB ni al pin 3V3.
Coloca 100 nF entre VDD y GND de cada PL9823.
Se mantiene la conexion directa de datos a 3,3 V que ya se probo. Si falla,
usa un 74AHCT125 alimentado a 5 V para adaptar ambas salidas.

## Archivos y comprobaciones

- src/main.cpp: servidor, validacion y guardado.
- src/lighting.h: configuracion, distribucion y efectos sin pausas bloqueantes.
- src/web_ui.h: pagina incluida en la memoria del ESP32.
- scripts/test-ui.mjs: pruebas de controles; ejecutar node scripts/test-ui.mjs.
- scripts/preview.mjs: simulacion local de la pagina; ejecutar node scripts/preview.mjs
  y abrir http://127.0.0.1:8765 en el mismo ordenador. No controla el ESP32.

La compilacion y las pruebas de controles se verificaron en el ordenador.
Los efectos y la persistencia en la placa requieren cargar el firmware y probar fisicamente.

## Programa de mitades por planta

Selecciona Mitades por planta (7 + 6) y pulsa Probar ajustes.
Secuencia: LED 1-7 -> 8-13 -> 14-20 -> 21-26 -> repetir.
Solo queda encendida una mitad en cada paso; el resto se apaga.
Usa Tiempo entre pasos para ajustar la velocidad. Este modo no usa LED por grupo.
Si cambias la cantidad de una planta, reparte sus mitades dando el LED sobrante a la primera.
Las plantas apagadas se omiten sin desplazar los indices de la tira.

## Mapa exacto de ventanas

Primera planta: [1,2,3], [4,5,6], [9,10,11], [12,13].
Segunda planta: [14], [16,17], [19,20], [21,22].
Se aplica a ventanas secuenciales, aleatorias, simultaneas y alternando plantas.
Los LED 7,8,15,18,23,24,25,26 quedan apagados en esos programas.
El modo de mitades y los programas de plantas completas siguen usando todos los LED.
El tamano automatico de grupo se sustituye por este mapa, disenado para 13 LED por planta.
Si se reduce una planta, los grupos se recortan a sus LED existentes.

## Prueba aislada de PL9823

El entorno prueba_pl carga src/pl_diagnostic.cpp en lugar del programa de la casa.
Conectar un unico PL9823 en GPIO23 (resistencia de 330 ohmios hasta DIN),
VDD a 5 V y GND comun con el ESP32. DOUT sin conectar.

Desde un terminal PowerShell de VS Code:

    & "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e prueba_pl -t upload

Debe alternar rojo, verde, azul y apagado, dos segundos por estado.
No crea Wi-Fi, no controla las WS2812 y no modifica los ajustes guardados.
El monitor serie a 115200 muestra el estado esperado para confirmar que se cargo la prueba.
Para restaurar la casa, usar Upload del entorno esp32dev o:

    & "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e esp32dev -t upload

Un LED azul fijo incluso durante APAGADO indica que no esta siguiendo los datos.
Comprobar DIN, masa comun, el primer LED y la adaptacion de datos de 3,3 a 5 V.

## Pagina principal para jugar

La ruta / tiene botones grandes con dibujos y dos secciones: historias y control manual.
La configuracion anterior se mantiene en /setup, accesible con Para mayores.

- Susto: todo apagado; a los 0,6 s aparece la calabaza; el farol 1 sube
  lentamente entre 1,4 y 3,4 s; el farol 2 entre 3,5 y 5,5 s; toda la casa
  se ilumina entre 5,7 y 7,5 s. Despues comienza el programa de ventanas
  seleccionado en el setup. La pocion y el fuego quedan apagados en esta historia.
- Pocion: primero fuego, despues pocion, calabaza, faroles y casa. A los
  7,9 s comienza el programa de ventanas elegido en el setup.
- Fiesta: aparecen todos los PL suavemente y despues toda la casa. A los
  3 s se activa el programa de ventanas elegido.
- A dormir: las luces que estaban habilitadas bajan de intensidad durante
  4 s y se apagan.

En modo manual se puede tocar pocion, fuego, farol 1, farol 2, calabaza,
casa abajo y casa arriba para encender o apagar cada una sin confirmacion.
Un toque manual interrumpe la historia y conserva el estado de las otras luces.
En manual las plantas quedan encendidas de forma fija con su color del setup;
los PL usan sus efectos configurados. Apagar todo actua inmediatamente.

Los botones infantiles no guardan ni cambian la configuracion del setup.
Se usan sus colores, brillos y cantidades; cada historia decide que elementos
enciende. Al reiniciar se recupera la configuracion que se guardo en el setup.
Aplicar desde el setup termina la historia y muestra ese programa de configuracion.

Archivos nuevos: src/playback.h (secuencias sin bloqueos) y src/home_ui.h (principal).
Pruebas de la principal: node scripts/test-home.mjs.
