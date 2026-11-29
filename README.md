# QUPA para ARGoS3

Plugin externo del robot QUPA de CoRAL–ESPOL. Incluye movimiento diferencial,
seis sensores de proximidad fijos, encoders de ruedas, LEDs, cámaras de blobs,
radio RAB, simple radio nativo y capacidades adicionales de simulación.

Desde la raíz del repositorio, con ARGoS3 y Lua compatibles instalados:

```bash
cmake -S src -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
export ARGOS_PLUGIN_PATH="$PWD/build${ARGOS_PLUGIN_PATH:+:$ARGOS_PLUGIN_PATH}"
(cd examples/experiments && argos3 -z -c encoders.argos)
```

Para la visualización:

```bash
(cd examples/experiments && argos3 -c test_qupa.argos)
```

Consultar el **[manual único del robot](docs/manual_qupa.md)** para instalación,
geometría, unidades, configuración XML, API Lua/C++, sensores, actuadores,
limitaciones e implementación de dispositivos nuevos.

## Verificación

Con pytest disponible:

```bash
cmake -S src -B build -DBUILD_TESTING=ON
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

Las pruebas cargan únicamente el QUPA compilado para la revisión. La referencia
es Ubuntu 24.04 con ARGoS beta59
(`3ef43eb857810a2a461a51f2574a9913cf56702f`). Los experimentos se ejecutan desde
`examples/experiments/`, como muestran los comandos anteriores. `arena_tams.argos` requiere recursos externos y queda fuera
de los ejemplos portables.

Licencia: [MIT](LICENSE).

Ejemplo de comunicación entre dos QUPA:

```bash
(cd examples/experiments && argos3 -z -c simple_radio.argos)
```
