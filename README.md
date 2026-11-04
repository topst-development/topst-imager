# TOPST Imager

TOPST Imager is an application for downloading and flashing operating system
images and firmware to TOPST boards on Windows and Linux. You can download the
official release images, or select your own FAI or ROM file by browsing or
dragging it into the window.

The current application version is **0.1.0**. The Windows executable is named
`TOPST Imager.exe`; the Linux binary is named `topst-imager`.

## Supported boards

| Board | Image format | Connection and flashing method |
| --- | --- | --- |
| TOPST D3-G | fai | VTC USB connection |
| TOPST AI-G | fai | USB COM port and Ethernet transfer |
| TOPST VCP-G | rom | USB COM port selection |

AI-G does not use the VTC USB driver. Set your PC's Ethernet adapter to
`192.168.0.8/24` yourself, and the app checks that the setting is in place.

## Features

- Official image list and download for each board
- Download timeout, automatic retry and resume for large images
- Temporary disk space check before and during download and extraction
- Download speed and estimated time remaining
- Custom FAI/ROM file selection and drag and drop
- Boot mode entry guidance for D3-G, AI-G and VCP-G
- AI-G Ethernet configuration check and USB COM port selection
- VCP-G USB COM port selection
- Image write progress based on the actual FWDN output
- VTC USB driver installation guidance for D3-G
- Switch the user interface between Korean, English, Japanese, Chinese
  (Simplified), Chinese (Traditional), Thai and German in the app options
- Follow the Windows light or dark system theme automatically
- Standalone GUI that runs without a separate terminal window
- FWDN diagnostic log saved under `%LOCALAPPDATA%` on Windows
- Copy error details, open the log folder and retry a failed operation

## Installation and launch (Windows)

Download `TOPST Imager.exe` from GitHub Releases and run it. The default
installation location is:

```text
%LOCALAPPDATA%\Programs\TOPST Imager
```

The setup wizard first shows the program and the version to be installed, and
continues only if you accept the end-user license agreement. On the components
page you can choose whether to create a desktop shortcut. When setup finishes,
the **Launch TOPST Imager** check box on the last page starts the app
immediately. The executable in the installation folder is `TOPST Imager.exe`,
and the window title shows the current version, for example
`TOPST Imager v0.1.0`.

The app opens at 910×610 and cannot be resized smaller. All supported languages
use the same screen layout.

The app and the installer run with standard user privileges. The Windows UAC
administrator prompt appears only for:

- Installing the VTC USB driver

Open **App Options** at the bottom left to choose a language (Korean, English,
Japanese, Simplified Chinese, Traditional Chinese, Thai or German). Press
**Save** to apply it without restarting the app. The chosen language is kept
for the next launch, while the light or dark appearance follows the Windows
system theme automatically.

For Linux, see [Building from source](#building-from-source).

## Basic usage

1. Start TOPST Imager.
2. Select the TOPST board you want to flash.
3. Select an official image or **Custom image**.
4. Follow the connection and boot mode instructions on screen.
5. Press **Start Flashing** to start writing the image.
6. Keep the board connected until the completion message appears.

A custom image can be opened with the file selection button or dragged onto the
image selection area. D3-G and AI-G use `.fai` files, and VCP-G uses `.rom`
files.

## Download restrictions and logs

Official packages are accepted only as ZIP files from
`https://topst-downloads.s3.ap-northeast-2.amazonaws.com`. The final address of
an HTTPS redirect is checked against the same rule, and if the catalog lists a
download size, it is compared with the number of bytes actually received. If a
download is interrupted, the app retries automatically up to two times and, if
the server supports HTTP Range, resumes from the position already received. If
it still fails after the automatic retries, you can resume from the error
screen with **Retry**. Because the official release packages are the trusted
source, the SHA-256 of the firmware ZIP is not verified.

For both official packages and custom images, FWDN is run only from the
`tools/fwdn_*` files bundled with the app. For an official package, the
`boot-firmware` and supporting boot files inside the extracted package are
used. For a custom `.fai` or `.rom`, the boot files in the matching
`tools/fwdn_*` folder of the app are used.

The remote catalog can be downloaded only as a JSON file from the same official
host, and the local cache is updated only if every downloadable entry in it also
uses an official package URL.

Application and FWDN logs are written to the following location on Windows:

```text
%LOCALAPPDATA%\Telechips\TOPST Imager\logs\topst-imager.log
```

Each log file is up to 5 MB and the five previous logs are rotated and kept. A
flashing failure screen shows the process error type, the exit code and the
recent FWDN error context. From the error screen you can copy the details or
open the log folder directly.

## Building from source

TOPST Imager builds on **Windows 10/11 (x86_64)** and **Linux (x86_64 and
arm64)** from the same CMake project. The platform-specific parts are selected
automatically at configure time:

| Area | Windows | Linux |
| --- | --- | --- |
| USB / serial detection | SetupAPI (`WindowsDeviceBackend`) | sysfs (`LinuxDeviceBackend`) |
| Serial port passed to FWDN | COM number, for example `7` | Device node, for example `/dev/ttyUSB0` |
| FWDN executables | `tools/fwdn_*/fwdn_*.exe` plus `VtcUsbPort.dll` | `tools/fwdn_*/fwdn_*` (no extension) |
| Package extraction | `tar.exe` (bsdtar, built into Windows) | `bsdtar` or `unzip` |
| VTC USB driver | Bundled installer (UAC prompt) | Not needed; use a udev rule |
| AI-G console capture | `TopstFwdnPty.exe` (ConPTY helper) | Not built; FWDN runs directly |
| Output binary | `TOPST Imager.exe` | `topst-imager` |

### Requirements

- Qt 6.12.0 or newer: Core, Gui, Network, Qml, Quick (plus Test for the test suite)
- CMake 3.25 or newer
- A C++17 compiler: MinGW 13 (Windows) or GCC 11+ / Clang (Linux)
- Ninja or Make (any CMake generator works)
- Inno Setup 7.x, only for the Windows installer

### Build on Windows

1. Install Qt 6.12.0 with the **MinGW 64-bit** kit and the matching MinGW
   toolchain using the [Qt Online Installer](https://www.qt.io/download-qt-installer).
   The scripts assume `C:\Qt\6.12.0\mingw_64` and `C:\Qt\Tools\mingw1310_64`.
2. Configure and build from a PowerShell prompt in the repository root:

   ```powershell
   $env:Path = "C:\Qt\Tools\CMake_64\bin;C:\Qt\6.12.0\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;$env:Path"
   cmake -S . -B build/windows -G "MinGW Makefiles" `
       -DCMAKE_BUILD_TYPE=Release `
       -DCMAKE_PREFIX_PATH=C:\Qt\6.12.0\mingw_64
   cmake --build build/windows --parallel
   ```

   The result is `build/windows/TOPST Imager.exe`, with `tools/` and
   `drivers/vtc/` copied next to it.
3. Run the tests (no board, network change or driver install is performed):

   ```powershell
   ctest --test-dir build/windows --output-on-failure
   ```

4. Create the installer and the portable ZIP in `release/` (requires Inno Setup 7;
   add `-SkipInstaller` to produce only the ZIP):

   ```powershell
   .\scripts\build-release.cmd
   ```

### Build on Linux

The steps below were verified on Ubuntu 22.04 with Qt 6.12.0 (GCC). Ubuntu 22.04
ships CMake 3.22, which is too old; install a newer one (`pip install cmake`
or the Kitware APT repository). Ubuntu 24.04 ships CMake 3.28.

1. Install the build dependencies (Debian/Ubuntu names):

   ```bash
   sudo apt-get install build-essential cmake ninja-build unzip \
       libgl1-mesa-dev libxkbcommon-dev libxkbcommon-x11-0 \
       libfontconfig1-dev libfreetype6-dev libdbus-1-3 libegl1
   ```

   `unzip` (or `bsdtar`) is also needed at run time to unpack official images.

2. Install Qt 6.12.0 for Linux (`gcc_64`) with the Qt Online Installer, or with
   [aqtinstall](https://github.com/miurahr/aqtinstall):

   ```bash
   pip install aqtinstall
   aqt install-qt linux desktop 6.12.0 linux_gcc_64 -m qtshadertools --outputdir ~/Qt
   ```

3. Configure and build:

   ```bash
   cmake -S . -B build/linux -G Ninja \
       -DCMAKE_BUILD_TYPE=Release \
       -DCMAKE_PREFIX_PATH=~/Qt/6.12.0/gcc_64
   cmake --build build/linux --parallel
   ```

   The result is `build/linux/topst-imager`, with `tools/` copied next to it.

4. Run the tests. `QT_QPA_PLATFORM=offscreen` allows them to run without a display:

   ```bash
   QT_QPA_PLATFORM=offscreen ctest --test-dir build/linux --output-on-failure
   ```

5. Run the application, or create a tarball (`build/linux/TOPST-Imager-<version>-Linux-<arch>.tar.gz`
   is written by `cpack`):

   ```bash
   ./build/linux/topst-imager
   cmake --build build/linux --target package
   ```

   The tarball does not bundle Qt. Target machines need the Qt 6.12 runtime
   libraries, or you can wrap the binary with a deployment tool such as
   `linuxdeploy` with its Qt plugin.

#### Linux FWDN tools

The repository ships only the Windows FWDN tools. On Linux, place the Linux
builds of the FWDN executables in the same folders, with the names below and the
executable bit set. The boot firmware and ROM files in these folders are shared
between platforms.

```text
tools/fwdn_d3/fwdn_d3     tools/fwdn_ai/fwdn_ai     tools/fwdn_vcp/fwdn_vcp
```

`tools/` is copied next to the binary at build time, and `cmake --install`/`cpack`
leave the Windows `*.exe` and `*.dll` files out of Linux packages. If an
executable is missing, the app reports the missing file when you select a custom
image or start flashing.

#### Linux device permissions

The application needs read/write access to the board's USB and serial devices
without running as root:

- Serial boards (AI-G and VCP-G) appear as `/dev/ttyUSB*` or `/dev/ttyACM*`.
  Add your user to the group that owns them (usually `dialout`), then log in again:

  ```bash
  sudo usermod -aG dialout "$USER"
  ```

- D3-G is accessed over USB in FWDN mode. Find its IDs with `lsusb` while the
  board is in Firmware Download Mode, then add a udev rule such as
  `/etc/udev/rules.d/99-topst.rules`:

  ```text
  SUBSYSTEM=="usb", ATTR{idVendor}=="<vid>", ATTR{idProduct}=="<pid>", MODE="0666"
  ```

  Reload with `sudo udevadm control --reload-rules && sudo udevadm trigger`.

  The VTC driver installation and driver-detection step is Windows-only. On
  both Linux x86_64 and Linux arm64, the D3-G flashing flow starts with the
  Firmware Download Mode guide and then checks the board connection.

- D3-G detection on Linux matches the USB manufacturer/product string against
  `*Telechips*`. If your board reports different strings, add a `hardware_ids`
  entry such as `VID_xxxx&PID_xxxx` (same format as Windows) under the device's
  `platforms.linux` section in `data/device-hardware.json`.

### CMake options

| Option | Default | Purpose |
| --- | --- | --- |
| `CMAKE_BUILD_TYPE` | none | Use `Release` for distributable builds |
| `CMAKE_PREFIX_PATH` | none | Qt installation, for example `C:\Qt\6.12.0\mingw_64` |
| `BUILD_TESTING` | `ON` | Build the CTest suites |
| `TOPST_ENABLE_DEVELOPER_OPTIONS` | `OFF` | Enable `--live-qml`, `--simulate-device` and `--catalog-url`. Never enable for releases |

### Cross-compile for Linux arm64

The same project cross-compiles to 64-bit Arm Linux (for example a Raspberry Pi
or an Arm development board) from an x86_64 Debian/Ubuntu host. The toolchain
file is `cmake/toolchains/aarch64-linux-gnu.cmake`. The steps below were
verified on Ubuntu 22.04 with Qt 6.12.0.

1. Install the cross compiler and the host build tools:

   ```bash
   sudo apt-get install build-essential cmake ninja-build python3-venv debootstrap \
       gcc-aarch64-linux-gnu g++-aarch64-linux-gnu
   ```

2. Create an arm64 sysroot with the headers and libraries Qt links against.
   Qt for Linux arm64 from the Qt installer or `aqtinstall` is built against
   Ubuntu 24.04-level glibc and libstdc++, so the sysroot must be at least that
   new (the script uses Ubuntu 24.04). It needs about 1 GB and network access.

   ```bash
   sudo bash scripts/create-arm64-sysroot.sh /opt/sysroot-arm64
   ```

3. Install Qt twice: the **arm64** build for linking and the **x86_64** build,
   whose tools (`moc`, `rcc`, `qmlcachegen`, ...) run on the build machine:

   ```bash
   python3 -m venv ~/.venvs/topst-aqt
   ~/.venvs/topst-aqt/bin/pip install aqtinstall
   ~/.venvs/topst-aqt/bin/aqt install-qt linux desktop 6.12.0 linux_gcc_64 -m qtshadertools --outputdir ~/Qt
   ~/.venvs/topst-aqt/bin/aqt install-qt linux_arm64 desktop 6.12.0 linux_gcc_arm64 -m qtshadertools --outputdir ~/Qt
   ```

4. Configure and build (tests are not built because the result cannot run on
   the build machine):

   ```bash
   cmake -S . -B build/arm64 -G Ninja \
       -DCMAKE_BUILD_TYPE=Release \
       -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/aarch64-linux-gnu.cmake \
       -DTOPST_AARCH64_SYSROOT=/opt/sysroot-arm64 \
       -DCMAKE_PREFIX_PATH=~/Qt/6.12.0/gcc_arm64 \
       -DQT_HOST_PATH=~/Qt/6.12.0/gcc_64 \
       -DBUILD_TESTING=OFF
   cmake --build build/arm64 --parallel
   cmake --build build/arm64 --target package
   ```

   The result is `build/arm64/topst-imager` and
   `build/arm64/TOPST-Imager-<version>-Linux-aarch64.tar.gz`.

5. Optionally smoke-test the binary on the build machine with `qemu-user`
   (`apt-get install qemu-user-static`):

   ```bash
   QT_QPA_PLATFORM=offscreen QEMU_LD_PREFIX=/opt/sysroot-arm64 \
       LD_LIBRARY_PATH=~/Qt/6.12.0/gcc_arm64/lib:/opt/sysroot-arm64/usr/lib/aarch64-linux-gnu \
       ./build/arm64/topst-imager
   ```

On the target board, install the Qt 6.12 arm64 runtime libraries (or copy
`~/Qt/6.12.0/gcc_arm64/lib` and `plugins`) and the same FWDN tools, serial and
USB permissions described above. Linux arm64 FWDN executables are not bundled
either.

### Continuous integration

`.github/workflows/ci.yml` builds and tests on `windows-2022` and `ubuntu-24.04`
for every push and pull request, packages the Linux tarball, and cross-builds
the arm64 tarball.

### Windows release files

Install [Inno Setup 7](https://jrsoftware.org/isdl.php), then run:

```powershell
.\scripts\build-release.cmd
```

The output is created in the `release` folder.

| File | Purpose |
| --- | --- |
| `TOPST Imager.exe` | Installer for a user account |
| `TOPST-Imager-<version>-Windows-x64.zip` | Portable distribution |
| `SHA256SUMS.txt` | Integrity check for the release files |

To create only the portable ZIP without Inno Setup, run:

```powershell
.\scripts\build-release.cmd -SkipInstaller
```

The version is read from the `project(TopstImager VERSION ...)` value in
[CMakeLists.txt](CMakeLists.txt). Changing it updates the window title and the
release file names.

## Code structure

`main.qml` owns the application-wide state, screen transitions, backend signal
connections and the assembly of the screen components. Each screen and dialog
is split into its own QML file by role.

- `DeviceSelectionPage.qml`: board selection
- `OperatingSystemSelectionPage.qml`: operating system and custom image mode selection
- `ImageSelectionPage.qml`: version or local image selection and drag and drop
- `FlashSetupPage.qml`: assembles the flashing steps
- `FlashPreparationPage.qml`: driver, VCP-G boot mode and AI-G network preparation
- `FlashConnectionPage.qml`: D3-G/AI-G boot mode and device connection setup
- `FlashProgressPage.qml`: download and image write progress
- `Sidebar.qml`, `SettingsPopup.qml`: shared navigation and options
- `Translations.js`: UI text in Korean, English, Japanese, Simplified Chinese,
  Traditional Chinese, Thai and German
- `AppSettings`: stores the language setting
- `AppSupport`: copies error details and opens the log folder
- `*Dialog.qml`, `*Button.qml`: reusable dialogs and buttons

Business logic such as flashing commands, downloads, device detection, serial
ports, and file validation lives in role-specific C++ classes under `src/`.
Presentation and layout stay in QML so the C++ backend and the UI have separate
responsibilities.

`--live-qml`, `--simulate-device`, `--catalog-url`, `--os-list` and
`--device-map` are available only in development builds configured with
`TOPST_ENABLE_DEVELOPER_OPTIONS=ON`. Default and release builds reject these
options.

## Tests

QtTest and CTest cover file drops, per-board steps, COM port selection, real
image progress, recovery of temporary folders after an abnormal exit, and the
official download URL policy. Run them with:

```powershell
$env:Path = "C:\Qt\Tools\CMake_64\bin;C:\Qt\6.12.0\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;$env:Path"
cmake -S . -B build/tests -G "MinGW Makefiles" `
    -DCMAKE_BUILD_TYPE=Debug `
    -DCMAKE_PREFIX_PATH=C:\Qt\6.12.0\mingw_64 `
    -DBUILD_TESTING=ON `
    -DTOPST_ENABLE_DEVELOPER_OPTIONS=OFF
cmake --build build/tests --parallel
ctest --test-dir build/tests --output-on-failure
```

The tests are split into security policy, FWDN output parser and QML
integration behavior. They do not write to a real board, change the network
configuration or install a driver. GitHub Actions runs the same CTest
configuration on Windows and Linux.

## Repository layout

```text
data/       Board and OS image catalog
deploy/     Windows executable manifest and resources
drivers/    Driver installer files provided with the app
images/     Logos and board guide images
installer/  Inno Setup installer definition and license agreement
qml/        User interface
scripts/    Release build scripts
src/        C++ source code
tests/      Regression tests
tools/      Per-board FWDN executables and boot firmware
```

`build`, `dist` and `release` are local build output and are excluded from Git.

## Before a public release

- Confirm the redistribution rights for the FWDN files in `tools` and the
  installer in `drivers/vtc`.
- Apply your organization's Windows code signing to the app, helpers and
  installer.
- Add a `LICENSE` file that matches the repository's visibility.

The bundled FWDN executables and the driver installer are not signed. Public
distribution without code signing may trigger Windows SmartScreen warnings.
