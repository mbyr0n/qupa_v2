# Error: Package 'argos3_simulator' not found

## If

When running `cmake ../src` inside `qupa_v2/build`, you get this error:

```
-- Checking for module 'argos3_simulator'
--   Package 'argos3_simulator', required by 'virtual:world', not found
CMake Error at /usr/share/cmake-3.28/Modules/FindPkgConfig.cmake:619 (message):
  The following required packages were not found:
   - argos3_simulator
```

## Cause

ARGoS **3.0.0-beta59** built from source does not generate the
`argos3_simulator.pc` file that `pkg-config` needs to locate the library,
even though ARGoS itself is correctly installed (the `argos3` binary,
headers, and `.so` files are present under `/usr/local`).

You can confirm this is your problem by running:

```bash
find / -name "argos3_simulator.pc" 2>/dev/null
```

If this returns nothing, you're hitting the same issue.

## Solution

Create the `.pc` file manually, pointing to where ARGoS was installed
(adjust the paths if your `argos3` is not in `/usr/local`; check with
`which argos3`):

```bash
sudo mkdir -p /usr/local/lib/pkgconfig
sudo tee /usr/local/lib/pkgconfig/argos3_simulator.pc > /dev/null << 'PCEOF'
prefix=/usr/local
libdir=${prefix}/lib/argos3
includedir=${prefix}/include

Name: argos3_simulator
Description: ARGoS3 Simulator
Version: 3.0.0
Libs: -L${libdir} -largos3core_simulator
Cflags: -I${includedir}
PCEOF
```

Add the path to your `PKG_CONFIG_PATH` permanently:

```bash
echo 'export PKG_CONFIG_PATH=/usr/local/lib/pkgconfig:$PKG_CONFIG_PATH' >> ~/.bashrc
source ~/.bashrc
```

Verify pkg-config can now find it:

```bash
pkg-config --modversion argos3_simulator
# Should print: 3.0.0
```

Re-run the `qupa_v2` build:

```bash
cd ~/qupa_v2
rm -rf build && mkdir build && cd build
cmake ../src \
  -DCMAKE_BUILD_TYPE=Release \
  -DARGOS_BUILD_FOR=simulator \
  -DCMAKE_INSTALL_PREFIX="/usr/local" \
  -DCMAKE_PREFIX_PATH="/usr/local"
make -j"$(nproc)"
sudo make install
```

## Notes

- This is an ARGoS 3.0.0-beta59 issue, not a `qupa_v2` issue. If ARGoS is
  updated to a version that generates the `.pc` file correctly, this
  workaround should no longer be necessary.
- If you built ARGoS with a `CMAKE_INSTALL_PREFIX` other than `/usr/local`,
  adjust `prefix=` in the `.pc` block accordingly.
