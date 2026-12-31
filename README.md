# neo6502-firmware
Firmware and emulators for the Neo6502 retro-computer

## The home page

The main documentation is at:

- http://www.neo6502.com

## Releases

The release zips contain pre-built firmware, emulators for Windows and *nixes,
scripts, utilities, the API reference (`api-listing.md`), the kernel include file for
assembly programs (`neo6502.inc`), and examples/demos of BASIC, C, and assembly programs.

- https://github.com/paulscottrobson/neo6502-firmware/releases

## Compilation

### Sources

Note that to build the firmware, additional third-party sources are required.
If not supplied, these will be downloaded automatically at build-time.
These are not needed to build the emulators however.
The automatic downloads, and the 'git' dependency may be avoided by collecting these sources manually.

* pico-sdk:   https://github.com/raspberrypi/pico-sdk/releases
* tinyusb:    https://github.com/hathach/tinyusb/releases
* PicoDVI:    https://github.com/Wren6991/PicoDVI/archive/master.tar.gz
* pico-fatfs: https://github.com/carlk3/no-OS-FatFS-SD-SPI-RPi-Pico/releases

Then explode the tarballs and set the following variables in the environment:

```
$ export PICO_SDK_FETCH_FROM_GIT=OFF
$ export PICO_SDK_PATH=/path/to/picosdk_sources
$ export PICO_TINYUSB_PATH=/path/to/tinyusb_sources
$ export PICO_DVI_PATH=/path/to/picodvi_sources
$ export PICO_FATFS_PATH=/path/to/picofatfs_sources
```

### Dependencies

- 'build-essential', 'base-devel', or equivalent (GCC for *nix binaries)
- 'x86_64-w64-mingw32-g++', or equivalent (GCC for windows binaries)
- 'gcc-arm-none-eabi' (GCC for ARM binaries)
- 'arm-none-eabi-newlib' (C stdlibs for bare-metal ARM target),
- '64tass' (6502 assembler)
- 'cmake'
- 'libsdl3-dev', 'sdl3', or equivalent (SDL3 development libraries, 3.2 or later)
- 'pkg-config' (only used by `make` to check that SDL3 is installed)
- 'python3' (needed for the firmware as well as the emulators)
    - 'pillow'
    - 'gitpython'
    - 'pyserial' (not needed at build-time - optional for uploading files via serial port)

All of the sources and dependencies are freely available.

Most distros have the dependencies packaged. Firmware has been successfully built on Arch, Fedora, Ubuntu, Debian and Solus. 

* Arch and derivative distributions:  
  The 64tass assembler is in the Arch AUR (or can be downloaded and compiled from the repository)  (https://aur.archlinux.org/packages/64tass).
  
  * Firmware only:
    ```
    $ sudo pacman -S arm-none-eabi-gcc arm-none-eabi-newlib cmake python-gitpython python-pillow
    ```
  * *nix emulator only:
    ```
    $ sudo pacman -S cmake python-gitpython python-pillow sdl3 zip
    ```
  * Windows emulator only:
    ```
    $ sudo pacman -S cmake mingw-w64-gcc python-gitpython python-pillow sdl3 zip
    ```
  * Everything (firmware, all emulators, documentation, examples, demos, etc):
    ```
    $ sudo pacman -S arm-none-eabi-gcc arm-none-eabi-newlib cmake git mingw-w64-gcc python-gitpython python-pillow sdl3 zip
    ```
  
* Debian/Ubuntu and other similar distributions (.deb):
  * Firmware only:
    ```
    $ sudo apt install 64tass build-essential cmake gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib python3 python3-pip
    ```
  * *nix emulator only:
    ```
    $ sudo apt install 64tass build-essential cmake libsdl3-dev pkg-config python3 python3-pip zip
    ```
  * Windows emulator only:
    ```
    $ sudo apt install 64tass build-essential cmake g++-mingw-w64-x86-64 libsdl3-dev pkg-config mingw-w64 python3 python3-pip zip
    ```
  * Everything (firmware, all emulators, documentation, examples, demos, etc):
    ```
    $ sudo apt install 64tass build-essential cmake g++-mingw-w64-x86-64 gcc-arm-none-eabi git libnewlib-arm-none-eabi libsdl3-dev pkg-config libstdc++-arm-none-eabi-newlib mingw-w64 python3 python3-pip zip
    ```
  * Then, for any of these, the Python modules (at the tested versions):
    ```
    $ pip install -r requirements.txt
    ```

* macOS (Homebrew), emulator:
  ```
  $ brew install 64tass cmake pkg-config python sdl3
  $ pip3 install -r requirements.txt
  ```

* Windows (native build, without WSL): install MinGW-w64, CMake, 64tass and Python. SDL3 is used from
  `C:\SDL3` if the `x86_64-w64-mingw32` folder of the SDL3 MinGW development package is unpacked there;
  otherwise the build downloads that package itself. The paths are set in `core/environment/windows.make`
  (`SDLDIR`, and `PYTHON`, which defaults to `c:\Python312\python.exe`).

### Build

Build the firmware only:

```
$ make firmware
```

Build the windows emulator only:

```
$ make windows
```

Build the *nix emulator only:

```
$ make linux
```

Build the mac emulator only:

```
$ make macos
```

Build everything (firmware, all emulators, examples, demos, etc):

```
$ make
```

These only rebuild what has changed. For a clean build of everything (as for a release), use:

```
$ make release
```

The firmware's third-party sources (Pico SDK, TinyUSB, PicoDVI, FatFS) are fetched once, at pinned
versions, into `core/firmware/build/_deps`; set `NEO_DEPS_DIR` to keep them somewhere else.

The emulators are built with CMake (`core/emulator/CMakeLists.txt`); the `make` targets above call it.
Once the firmware headers have been generated (`make -C core/firmware prelim`) it can be used directly:

```
$ cmake -S core/emulator -B core/emulator/build/native && cmake --build core/emulator/build/native
$ cmake -S core/emulator -B core/emulator/build/windows -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake
$ cmake --build core/emulator/build/windows
```

The Windows cross build downloads the SDL3 MinGW development package the first time, and puts `SDL3.dll` next to `neo.exe`.

### Tests

After building the emulator, run the BASIC tests headless (no window is opened):

```
$ python3 core/tests/run_tests.py
```

Each test in `core/tests/basic/` is a BASIC program using `ASSERT`. A failing test reports
the last line that completed. CI runs these after every build.

To test the emulator's 65C02 cycle counts, for every opcode:

```
$ cmake --build core/emulator/build/native --target cpu-timing-tests
$ ctest --test-dir core/emulator/build/native --output-on-failure
```

### Documentation built with the firmware

- `bin/api-listing.md` : the API reference (every group and function), generated from the API
  definitions in `core/firmware/common/config/`.
- `bin/neo6502.inc` : the kernel entry points, for assembly programs.

`examples/assembly/neo6502.asm.inc` has named constants for the whole API;
`python3 core/tests/check_api_include.py` checks it still matches (CI runs this).

### Uploading Firmware

The build makes two firmware images in `bin/`: `firmware_usb.uf2` (storage on a USB stick) and
`firmware_sd.uf2` (storage on an SD card).

* **USB (no programmer needed):** hold the board's BOOT (BOOTSEL) button while connecting it by USB, so the
  RP2040 appears as a USB drive, then copy the `.uf2` file onto that drive. It restarts with the new firmware.
* **Debug probe:** `make -C core/firmware run` builds the firmware (USB storage unless `STORAGE=SDCARD` is
  given) and programs it with OpenOCD and a CMSIS-DAP probe (e.g. a Raspberry Pi Debug Probe);
  `make -C core/firmware upload` programs the last one built. At the time of writing, OpenOCD often has to
  be built from source for CMSIS-DAP v2 support, which usually needs libusb1.
