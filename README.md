# Argos QUPA robot

The QUPA robot is a modular, low-cost platform developed in Ecuador by the CoRAL laboratory at the Escuela Superior Politécnica del Litoral (ESPOL). Designed and focuses on swarm robotics applications. The platform is built to be easy to assemble and operate.

### Key Features
- **Omnidirectional camera**
- **6 proximity sensors**
- **1 ground color sensor**
- **5 LEDs**
- **UV-LEDs**

![QUPA ARENA](examples/experiments/images/qupas_argops3.png)

*Current Development:* A gripper mechanism is currently being implemented for the robot.

## Complete Compilation Guide

This repository builds an external ARGoS3 robot plugin. The CMake project is in
`src/`, not in the repository root, so the plugin must be configured with
`cmake ../src` from a separate `build/` directory.

### 1. Clone the Repository

```bash
git clone https://github.com/mbyr0n/qupa_v2.git
cd qupa_v2
```

Before compiling, verify that the CMake entry point exists:

```bash
ls src/CMakeLists.txt
```

Expected output:

```text
src/CMakeLists.txt
```

If this file is missing, you are probably in the wrong directory or the
repository clone is incomplete. Do not run `cmake .` from the repository root.

### 2. Install System Dependencies

The QUPA plugin requires ARGoS3, Qt5, OpenGL/GLU, Lua and CMake.

Ubuntu 24:

```bash
sudo apt update
sudo apt install build-essential cmake git \
  libfreeimage-dev libfreeimageplus-dev \
  qtbase5-dev libqt5opengl5-dev qtwayland5 \
  freeglut3-dev libxi-dev libxmu-dev \
  liblua5.3-dev lua5.3 pkg-config
```

Ubuntu 24 does not ship `qt5-default`. Qt6 is the default Qt version, but ARGoS3
needs Qt5, so `qtbase5-dev` and `libqt5opengl5-dev` are installed explicitly.

### 3. Build and Install ARGoS3

The plugin has been tested with ARGoS3 installed under `/usr/local`.

```bash
git clone https://github.com/ilpincy/argos3.git
cd argos3
git checkout 3ef43eb857810a2a461a51f2574a9913cf56702f # 3.0.0-beta59
mkdir -p build_simulator
cd build_simulator
cmake ../src \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr/local \
  -DARGOS_BUILD_FOR=simulator
make -j"$(nproc)"
sudo cmake --install .
sudo ldconfig
```

Verify the ARGoS3 installation:

```bash
argos3 --version
argos3 -q all
```

`argos3 -q all` should print the available actuators, sensors, media,
visualizations and entities without fatal errors. For native tag support, check
that the output includes `tag` under `AVAILABLE MEDIA`.

### 4. Compile the QUPA Plugin

Return to the QUPA repository and configure CMake from `build/` using `../src`:

```bash
cd ~/qupa_v2
ls src/CMakeLists.txt
cmake -S src -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build --parallel
```

Expected build artifact:

```bash
ls build/libargos3plugin_simulator_qupa.so
```

For development, you can load the plugin directly from `build/` without a global
install:

```bash
export ARGOS_PLUGIN_PATH="$HOME/qupa_v2/build${ARGOS_PLUGIN_PATH:+:$ARGOS_PLUGIN_PATH}"
```

To make that permanent, add the export line to your shell startup file
(`~/.bashrc`, `~/.zshrc`, etc.).

Alternatively, install the plugin globally:

```bash
sudo cmake --install build
sudo ldconfig
```

### 5. Verify That ARGoS Loads QUPA

From the repository root:

```bash
cd ~/qupa_v2
export ARGOS_PLUGIN_PATH="$HOME/qupa_v2/build${ARGOS_PLUGIN_PATH:+:$ARGOS_PLUGIN_PATH}"
argos3 -q all
```

Check that the output includes:

```text
[ qupa ]
```

under `AVAILABLE ENTITIES`, and QUPA sensors such as:

```text
[ qupa_proximity (default) ]
```

under `AVAILABLE SENSORS`.

### 6. Run an Example

```bash
cd ~/qupa_v2
export ARGOS_PLUGIN_PATH="$HOME/qupa_v2/build${ARGOS_PLUGIN_PATH:+:$ARGOS_PLUGIN_PATH}"
argos3 -c examples/experiments/test_qupa.argos
```

Lua example controllers live in `examples/controllers/lua`.

### 7. Troubleshooting

#### CMake says there is no `CMakeLists.txt`

You are probably running CMake from the wrong directory. The repository root does
not contain `CMakeLists.txt`; the CMake project starts at `src/CMakeLists.txt`.

Correct flow:

```bash
cd ~/qupa_v2
cmake -S src -B build
cmake --build build --parallel
```

Incorrect flow:

```bash
cd ~/qupa_v2
cmake .
```

#### CMake cannot find ARGoS

This usually means ARGoS3 was not installed in the prefix passed to CMake. This
README assumes `/usr/local`.

Check:

```bash
argos3 --version
ls /usr/local/share/argos3/cmake
```

If ARGoS was installed somewhere else, pass that prefix when configuring QUPA:

```bash
cmake ../src \
  -DCMAKE_BUILD_TYPE=Release \
  -DARGOS_BUILD_FOR=simulator \
  -DCMAKE_INSTALL_PREFIX=/path/to/argos/install/prefix
```

#### ARGoS does not find the `qupa` entity

Build the plugin and make sure ARGoS can see the generated shared library:

```bash
cd ~/qupa_v2/build
ls libargos3plugin_simulator_qupa.so
export ARGOS_PLUGIN_PATH="$HOME/qupa_v2/build${ARGOS_PLUGIN_PATH:+:$ARGOS_PLUGIN_PATH}"
argos3 -q all
```

If you prefer global installation, run `sudo cmake --install build` from the repository root and then
`sudo ldconfig`.

#### Compilation fails on `tag_equipped_entity.h` or `tag_medium.h`

The current QUPA code uses ARGoS native tag support. Your ARGoS installation must
provide these headers:

```bash
ls /usr/local/include/argos3/plugins/simulator/entities/tag_equipped_entity.h
ls /usr/local/include/argos3/plugins/simulator/media/tag_medium.h
```

If they are missing, rebuild/install a recent ARGoS3 version that includes tag
support, or configure QUPA against the ARGoS prefix that contains those headers.

#### The tag does not appear

Native tags are opt-in per robot. The `.argos` file must define a tag medium and
the QUPA entity must reference it. When enabled, the tag is also rendered as a
checkerboard square on top of the robot in the 3D visualization.

Required media section:

```xml
<media>
  <tag id="tags" index="grid" grid_size="5,5,5" />
</media>
```

Required QUPA attribute:

```xml
<qupa id="q0" marker_id="0" tag_medium="tags">
  <body position="0,0,0" orientation="0,0,0" />
  <controller config="my_controller" />
</qupa>
```

`examples/experiments/test_qupa.argos` already enables tags. Most other examples
do not, so they will not show a tag unless you add `tag_medium="tags"` and the
matching `<tag id="tags" ... />` medium. `marker_id` becomes the tag payload; if
`marker_id` is omitted, QUPA derives it from trailing digits in the entity id and
falls back to `0` when no trailing digits exist.

The robot 3D model is rendered from `qupa.obj` at runtime (not baked into the
code). The OBJ file lives in the plugin directory and is transformed to match
the physical body dimensions (scale 1.13×, Y-up to Z-up rotation).

## Media Material

Here you can find a some examples (click on the image to show the video).

1. Simple simulation with the QUPA robot
[![Example 1](examples/experiments/images/frame_0202.png)](https://drive.google.com/file/d/1NISa6QuCtN9FcV-uvQB4OstGJXl4G2BH/view?usp=sharing) 

2. Making experiments example 1
[![Example 1](examples/experiments/images/frame_04608.png)](https://drive.google.com/file/d/1CMT9WoHcIdt_1VtyqQ2vo7GJ7JlBuMgB/view?usp=sharing) 

3. Making experiments example 2
[![Example 1](examples/experiments/images/example1.png)](https://drive.google.com/file/d/18gKZoMNuN__hlouXpRjukzwSWbfgSCyx/view?usp=drive_link)

## Reproducibility

The supported baseline is Ubuntu 24.04 with ARGoS `3.0.0-beta59`, pinned to
commit `3ef43eb857810a2a461a51f2574a9913cf56702f`. ARGoS supports UNIX systems;
Windows is not a supported target. The GitHub Actions workflow builds ARGoS and
this plugin from clean checkouts, then runs a one-second headless experiment:

```bash
export ARGOS_PLUGIN_PATH="$PWD/build${ARGOS_PLUGIN_PATH:+:$ARGOS_PLUGIN_PATH}"
argos3 -z -c examples/experiments/smoke_test.argos
```

All documented experiment commands must be run from the repository root so
paths beginning with `examples/` resolve consistently.

### External experiment

`examples/experiments/arena_tams.argos` is retained as research data, but is not
part of the reproducible examples. It requires the unpublished
`control_qupa2.lua` controller and `libarena_led_program.so` loop-functions
plugin. Its `/home/byron/collective_qupa/...` paths must not be used as an
installation test.

## License

This project is distributed under the [MIT License](LICENSE).
