# Manual del plugin QUPA para ARGoS3

## Alcance

Este repositorio implementa un robot QUPA para simulación en ARGoS3. La entidad
`qupa` reúne el cuerpo, las ruedas y los dispositivos; los sensores simulados
calculan las lecturas y las interfaces de control las exponen a C++ y Lua.
No es un driver ROS ni controla hardware físico.

Se conservan las capacidades adicionales del plugin anterior, aunque algunas no
estén usadas por los ejemplos principales. Su presencia no confirma que estén
instaladas en el robot físico: la torreta, pinza, escáner, 24 sensores de luz,
cámara perspectiva y dos conjuntos de sensores de suelo requieren contrastarse
con el montaje real. El modelo actual crea dos LEDs (uno de anillo y un beacon);
no representa todavía los cinco LEDs anunciados para la plataforma física.

## Compilar, instalar y probar

Requisitos: ARGoS3 con soporte Lua, compilador C++17, CMake >=3.16, pkg-config y
Lua 5.3 compatible con el ARGoS instalado. Qt5/OpenGL se utilizan cuando ARGoS
incluye su visualización Qt. La referencia del proyecto es Ubuntu 24.04 y ARGoS
beta59, commit `3ef43eb857810a2a461a51f2574a9913cf56702f`.

Desde la raíz del repositorio:

```bash
cmake -S src -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
export ARGOS_PLUGIN_PATH="$PWD/build${ARGOS_PLUGIN_PATH:+:$ARGOS_PLUGIN_PATH}"
(cd examples/experiments && argos3 -z -c encoders.argos)
(cd examples/experiments && argos3 -c test_qupa.argos)
```

Para ARGoS en un prefijo propio, añadir `-DCMAKE_PREFIX_PATH=/ruta/argos`.
La biblioteca generada es `build/libargos3plugin_simulator_qupa.so`.
Para instalar sin privilegios:

```bash
cmake --install build --prefix "$PWD/install"
```

Se instalan biblioteca, modelos OBJ/MTL y cabeceras. Las cabeceras públicas
mantienen la convención `argos3/plugins/robots/qupa/...`, aunque las fuentes del
repositorio tengan una estructura más corta. Los modelos se instalan en el
directorio de modelos Qt de ARGoS. La búsqueda de modelos de la visualización
puede depender del prefijo con el que se compiló ARGoS; para GUI usar un prefijo
coherente y comprobar que `qupa.obj` y `qupa.mtl` están disponibles allí.

Para las pruebas se necesita pytest (`python3-pytest` en Ubuntu):

```bash
cmake -S src -B build -DBUILD_TESTING=ON
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

El ejecutor de pruebas carga explícitamente la biblioteca QUPA de ese build y
las dependencias ARGoS necesarias. No busca ni carga el QUPA instalado globalmente.
Esto evita validar por accidente una versión anterior. No es necesario instalar
el plugin globalmente para probarlo.

## Organización del código

```text
src/
  CMakeLists.txt
  control_interface/   API de sensores y actuadores para C++ y Lua
  simulator/           Entidad, sensores, actuadores y modelos físicos
    models/            Modelo visual OBJ y materiales MTL
examples/
  controllers/         Controladores Lua directamente en esta carpeta
  experiments/         Configuraciones .argos e imágenes de arena
tests/                 Pruebas de comportamiento y ejecutor C++
```

`qupa_entity.h/.cpp` define la geometría. Los modelos físicos comparten el radio
y la altura de esa entidad y obtienen la separación entre ruedas desde sus
posiciones. No hay un archivo separado de constantes. Las funciones
`CreateWheels`, `CreateLEDs`, `CreateProximity`, `CreateLight`, `CreateGripper`,
`CreateGround` y `CreateDistanceScanner` comparten la construcción entre XML y C++.

## Geometría, unidades y motores físicos

- Radio del cuerpo: 0.07 m; altura física compartida: 0.146899733 m.
- Separación entre centros de ruedas: 0.14 m; radio de rueda: 0.029112741 m.
- Proximidad: exactamente seis sensores, a 0°, −45°, +45°, −90°, +90° y 180°.
  Sus rayos parten del perímetro a 0.03 m de altura y tienen alcance de 0.20 m.
  La lectura satura en 1 hasta 0.04 m y cae linealmente hasta 0 a 0.20 m.
- Cámara omnidireccional: altura 0.22 m; apertura XML predeterminada 80°.
  Se conserva la apertura 60° del experimento `qupas_camara.argos`.
- Tag: altura 0.24 m y lado 0.08 m. Estas alturas exceden el cilindro del cuerpo:
  el modelo de colisión es una aproximación, no el CAD completo.

XML usa posiciones en metros y orientación en grados, orden Z,Y,X. La API de
movimiento Lua recibe cm/s; los encoders QUPA devuelven metros por paso. Los
ángulos de sensores y órdenes angulares Lua son radianes salvo indicación expresa.

`dynamics2d` incluye colisiones y la mecánica de pinza/torreta. `pointmass3d`
implementa movimiento cinemático diferencial: no reproduce esas interacciones.
La equivalencia entre ambos motores se comprueba para encoders, no para todos
los dispositivos adicionales.

## Configuración mínima y movimiento

```xml
<controllers>
  <lua_controller id="control">
    <actuators><differential_steering implementation="default" /></actuators>
    <sensors>
      <qupa_proximity implementation="default" />
      <qupa_encoder implementation="default" />
    </sensors>
    <params script="../controllers/encoders.lua" />
  </lua_controller>
</controllers>
```

Dentro de `<arena>`:

```xml
<qupa id="q0">
  <body position="0,0,0" orientation="0,0,0" />
  <controller config="control" />
</qupa>
```

El archivo completo requiere también `<framework>`, `<physics_engines>` y
`<media>`: consultar `examples/experiments/encoders.argos`.

```lua
robot.wheels.set_velocity(5, 5)   -- avance: cm/s, izquierda y derecha
robot.wheels.set_velocity(-5, 5)  -- giro
robot.wheels.set_velocity(0, 0)   -- parada
```

## Sensores y actuadores

Los dispositivos se activan declarándolos en `<sensors>` o `<actuators>` del
controlador. Crear su componente en la entidad no basta para disponer de su API.

| Dispositivo | Declaración XML | API Lua y unidades |
|---|---|---|
| Ruedas, actuador | `differential_steering`, `default` | `robot.wheels.set_velocity(left,right)`, cm/s |
| Proximidad | `qupa_proximity`, `default` | `robot.proximity[i].value`, 0–1; `.angle`, rad |
| Encoder de ruedas | `qupa_encoder`, `default` | `robot.wheels.encoder.distance_left/right`, m/paso; `.axis_length`, m |
| Suelo gris, cuatro lecturas | `qupa_motor_ground`, `rot_z_only` | `robot.motor_ground[i].value`, 0–1; `.offset`, cm |
| Suelo binario, ocho lecturas | `qupa_base_ground`, `rot_z_only` | `robot.base_ground[i].value`, 0 o 1; `.offset`, cm |
| Luz, 24 lecturas | `qupa_light`, `rot_z_only` | `robot.light[i].value`, 0–1; `.angle`, rad |
| LEDs, actuador genérico | `leds`, `default`, `medium="leds"` | `robot.leds.set_single_color(i,"red")`, `set_all_colors("red")` |
| Cámara omnidireccional de blobs | `colored_blob_omnidirectional_camera`, `rot_z_only`, `medium="leds"` | `robot.colored_blob_omnidirectional_camera`, blobs de LEDs |
| Cámara perspectiva de blobs | `colored_blob_perspective_camera`, `default`, `medium="leds"` | `robot.colored_blob_perspective_camera`, blobs de LEDs |
| Radio, actuador genérico | `range_and_bearing`, `default` | `robot.range_and_bearing.set_data(i,byte)` |
| Radio, sensor genérico | `range_and_bearing`, `medium`, `medium="rab"` | `robot.range_and_bearing[i]`: `.range` en cm, `.horizontal_bearing` en rad, `.data` |
| Torreta, actuador | `qupa_turret`, `default` | `robot.turret.set_position_control_mode()`, `.set_rotation(rad)`, `.set_speed_control_mode()`, `.set_rotation_speed(valor)`, `.set_passive_mode()` |
| Encoder de torreta | `qupa_turret_encoder`, `default` | `robot.turret.rotation`, rad |
| Pinza, actuador | `qupa_gripper`, `default` | `robot.gripper.lock_positive()`, `.lock_negative()`, `.unlock()` |
| Escáner, actuador | `qupa_distance_scanner`, `default` | `robot.distance_scanner.enable()`, `.disable()`, `.set_angle(rad)`, `.set_rpm(rpm)` |
| Escáner, sensor | `qupa_distance_scanner`, `rot_z_only` | `robot.distance_scanner.short_range/long_range`: entradas con `.angle` en rad y `.distance` en cm |
| Batería genérica | `battery`, `default` | `robot.battery.available_charge`, fracción de carga |

La orden de velocidad de torreta conserva la conversión heredada `pi/30 * valor`
a rad/s; no es una calibración del motor físico. La pinza se conserva como
capacidad simulada; las pruebas verifican sus órdenes, no una tarea de agarre.
En escáner, −1 indica objeto demasiado cercano y −2 ausencia de intersección.

### Proximidad fija

```lua
for i, reading in ipairs(robot.proximity) do
   log(string.format("sensor %d: %.3f, %.3f rad", i, reading.value, reading.angle))
end
```

No se admite un bloque `<proximity>` dentro de `<qupa>`: se rechaza en la
inicialización con un mensaje explícito. Así cantidad, posiciones y ángulos
mantienen el contrato del robot de seis sensores.

### Encoders

```lua
local e = robot.wheels.encoder
local ds = (e.distance_left + e.distance_right) / 2
local dyaw = (e.distance_right - e.distance_left) / e.axis_length
```

Las distancias son incrementos del último paso, con signo; no son acumulados.
El sensor integra la velocidad de rueda de la simulación, por lo que puede
indicar recorrido aunque una colisión impida avanzar. No equivale a una medición
física ni al desplazamiento real del cuerpo. Al reiniciar, las distancias vuelven
a cero y se conserva la separación entre ruedas. Evitar habilitar simultáneamente
el sensor genérico `differential_steering`: ambos escriben en `robot.wheels.encoder`
y el genérico usa otras unidades.

En C++, obtener la interfaz con `GetSensor<CCI_QupaEncoderSensor>("qupa_encoder")`
y llamar a `GetReading()`. Incluir
`<argos3/plugins/robots/qupa/control_interface/ci_qupa_encoder_sensor.h>` después
de instalar el plugin; enlazar el controlador con la biblioteca QUPA.

### Suelo y luz

```xml
<qupa_motor_ground implementation="rot_z_only" noise_level="0" />
<qupa_base_ground implementation="rot_z_only" noise_level="0" />
<qupa_light implementation="rot_z_only" noise_level="0" show_rays="false" />
```

Los sensores de suelo requieren una entidad `<floor>`; el ejemplo sandbox usa
una imagen. Los cuatro primeros sensores del componente equipado son grises;
los ocho siguientes, binarios. Sus offsets publicados se obtienen de la entidad
para evitar duplicar posiciones. El sensor de luz consulta entidades `<light>`;
la cámara de blobs detecta LEDs, no esas mismas fuentes de luz.

### Medios, radio y cámaras

Declarar en la raíz del experimento los medios necesarios:

```xml
<media>
  <led id="leds" index="grid" grid_size="4,4,2" />
  <range_and_bearing id="rab" index="grid" grid_size="4,4,2" />
  <tag id="tags" index="grid" grid_size="4,4,2" />
</media>
```

El radio usa `rab_range` en metros y `rab_data_size` en bytes como atributos de
`<qupa>`. La cámara omnidireccional acepta `omnidirectional_camera_aperture` en
grados. La perspectiva acepta `perspective_camera_front` (false mira hacia arriba),
`perspective_camera_aperture` en grados, `perspective_camera_focal_length` y
`perspective_camera_range` en metros. Su anclaje se transforma junto con el cuerpo
en `dynamics2d`.

Las cámaras genéricas comienzan deshabilitadas: llamar a
`robot.colored_blob_omnidirectional_camera.enable()` en `init()` (o a
`robot.colored_blob_perspective_camera.enable()` para la perspectiva).

Las cámaras genéricas exponen detecciones sintéticas de LEDs, no imágenes RGB
ni detección local de AprilTags.

### Simple radio nativo de ARGoS

Es opcional y puede coexistir con range-and-bearing. Crear el medio una sola vez
en `<media>`:

```xml
<simple_radio id="wifi" index="grid" grid_size="4,4,2" />
```

Cada robot que participa necesita los atributos
`simple_radio_medium="wifi" simple_radio_range="1"` en su elemento `<qupa>`.
El alcance se expresa en metros, debe ser finito y mayor que cero, y por defecto
es 3 m. El radio se monta a 0.08 m sobre el anclaje del cuerpo y sigue su posición.
Sin `simple_radio_medium` el componente no se crea y los experimentos existentes
no requieren un medio adicional. El identificador `wifi` es un nombre elegido
para el medio, no una simulación del estándar Wi-Fi.

En el controlador, declarar tanto en `<actuators>` como en `<sensors>`:

```xml
<simple_radios implementation="default" />
```

El medio se selecciona en el robot; no necesita repetirse en estos dos dispositivos.
El nombre del medio XML es **simple_radio** (singular); el de los dispositivos es
**simple_radios** (plural). La interfaz del QUPA se llama `radio`:

```lua
robot.simple_radios.radio.send({sender=robot.id, value=42})
for _, message in ipairs(robot.simple_radios.radio.recv) do
   log(message.sender .. ": " .. tostring(message.value))
end
```

`send` recibe una tabla Lua; `recv` contiene las tablas recibidas en la actualización
actual. Se difunde a los radios dentro del alcance del transmisor y del mismo medio,
sin recepción propia. No hay dirección de destino automática: un campo `sender` o
`destination` lo interpreta el controlador. No modela pérdidas, interferencia,
oclusiones, límites de ancho de banda ni el protocolo ESP-NOW. La recepción no
incluye distancia o bearing en esta interfaz Lua; para eso conservar RAB.

En C++, usar las interfaces genéricas `CCI_SimpleRadiosActuator` y
`CCI_SimpleRadiosSensor` de ARGoS. Los mensajes son `CByteArray`; las tablas Lua se
serializan con el formato de ARGoS, por lo que C++ y Lua requieren acordar el formato.
El constructor C++ de `CQupaEntity` acepta como últimos parámetros el id del medio
y el alcance, ambos opcionales.

Ejemplo de dos robots, con salida en terminal:

```bash
cd examples/experiments
argos3 -z -c simple_radio.argos
```

### Tags y batería

Para que un sensor externo compatible vea el tag:

```xml
<qupa id="q0" marker_id="12" tag_medium="tags">
  <body position="0,0,0" orientation="0,0,0" />
  <controller config="control" />
</qupa>
```

`marker_id` se transmite como payload textual. Si falta, se utilizan los dígitos
finales del id; sin ellos, se usa 0 y se emite una advertencia. El dibujo de GUI
es un checkerboard ilustrativo, no un AprilTag óptico válido para una cámara real.

Dentro de `<qupa>` puede declararse `<battery model="time" factor="1e-5"/>`.
Sin modelo de descarga, la carga no se agota. La batería y sus modelos son
componentes genéricos ARGoS; su fidelidad depende de los parámetros elegidos.

## Implementar un dispositivo nuevo

1. Definir la lectura o las órdenes y sus unidades en `control_interface/`.
   Heredar de `CCI_Sensor` o `CCI_Actuator`. Para Lua, crear la tabla en
   `CreateLuaState()` y actualizarla en `ReadingsToLuaState()`.
2. Si requiere montaje, añadirlo en `qupa_entity`, compartiendo la construcción
   entre las rutas XML y C++. Mantener el controlador como último componente.
3. Implementar el adaptador en `simulator/`, heredando de `CSimulatedSensor` o
   `CSimulatedActuator` y de su interfaz. En `SetRobot()` enlazar componentes;
   en `Init()` validar parámetros; en `Update()` calcular la lectura o aplicar
   la orden; en `Reset()` restablecer el estado temporal.
4. Registrar con `REGISTER_SENSOR` o `REGISTER_ACTUATOR`: el nombre y la
   implementación deben coincidir con el XML. Añadir archivos y cabeceras de
   instalación a `src/CMakeLists.txt`.
5. Crear un ejemplo Lua mínimo y una prueba de comportamiento que falle antes
   de implementar la función. Comprobar resultados, unidades y reinicio; no
   limitarse a comprobar que una cadena aparece en el código.
6. Actualizar esta tabla y documentar los motores físicos soportados.

Para modificar la geometría de los seis sensores existentes, hacerlo en
`qupa_entity`; su interfaz recoge las direcciones del componente equipado. No
cambiar la cantidad sin rediseñar explícitamente el contrato de seis sensores.

## Ejemplos y diagnóstico

`encoders.argos` demuestra avance y lectura de encoders. `smoke_test.argos`
comprueba la carga básica. `test_qupa.argos` activa LEDs y tags. `qupas_camara.argos`
y `arena_qupas.argos` utilizan blobs omnidireccionales. `qupa_sandbox.argos`
combina varios dispositivos. Ejecutar los archivos .argos desde `examples/experiments/`: las rutas de controladores (`../controllers/`) e imágenes (`images/`) se resuelven desde ese directorio.

`arena_tams.argos` es un experimento externo de investigación: depende de un
controlador y loop-functions ajenos al plugin. No forma parte de las pruebas
portables y conserva sus referencias externas.

Si un dispositivo no aparece, revisar nombre XML, implementación y CMake.
Si falla una tabla Lua, revisar que el dispositivo esté declarado. Los errores
Lua de ARGoS no siempre producen un código de salida distinto de cero: las pruebas
deben comprobar mensajes y resultados. Si hay dos versiones QUPA instaladas,
usar el ejecutor de pruebas para verificar exclusivamente el build elegido.
