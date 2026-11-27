# TOPST Imager

TOPST Imager is an application for downloading and flashing operating system
images and firmware to TOPST boards on Windows and Linux. You can download the
official release images, or select your own FAI or ROM file by browsing or
dragging it into the window.

The current application version is **0.9.0-b**. The Windows executable is named
`TOPST Imager.exe`; the Linux binary is named `topst-imager`.

## Supported boards

| Board | Image format | Connection and flashing method |
| --- | --- | --- |
| TOPST D3-G | `.fai` | VTC USB connection |
| TOPST AI-G | `.fai` | USB serial port and Ethernet transfer |
| TOPST VCP-G | `.rom` | USB serial port selection |

AI-G does not use the VTC USB driver. Set the wired Ethernet adapter connected
to AI-G to `192.168.0.8/24`; the app checks the selected adapter but does not
change its network configuration.

## Features

- Official image list and download for each board
- Download timeout, automatic retry and resume for large images
- Temporary disk space check before and during download and extraction
- Download speed and estimated time remaining
- Custom FAI/ROM file selection and drag and drop
- Boot mode entry guidance for D3-G, AI-G and VCP-G
- AI-G Ethernet configuration check and USB COM port selection
- VCP-G USB COM port selection
- Temporary Linux read/write access for the selected AI-G or VCP-G USB
  serial device, without running the app or FWDN as root
- Image write progress based on the actual FWDN output
- Windows VTC USB driver installation guidance for D3-G
- Switch the user interface between Korean, English, Japanese, Chinese
  (Simplified), Chinese (Traditional), Thai and German in the app options
- Follow the operating system's light or dark theme automatically
- Standalone GUI that runs without a separate terminal window
- Application and FWDN diagnostic logs on Windows and Linux
- Copy error details, open the log folder and retry a recoverable package
  download
- Open the TOPST Imager user guide and TOPST Community from App Options

## Installation and launch (Windows)

Download `TOPST-Imager-<version>-Windows-x64-Setup.exe` from GitHub Releases
and run it (for example, `TOPST-Imager-0.9.0-b-Windows-x64-Setup.exe`). The default
installation location is:

```text
%LOCALAPPDATA%\Programs\TOPST Imager
```

The setup wizard first shows the program and the version to be installed. On
the components page you can choose whether to create a desktop shortcut. When
setup finishes, the **Launch TOPST Imager** check box on the last page starts
the app immediately. The executable in the installation folder is
`TOPST Imager.exe`, and the window title shows the current version, for example
`TOPST Imager v0.9.0-b`. The installed application directory includes the
project license and third-party notices.

The app opens at 910×610 and cannot be resized smaller. All supported languages
use the same screen layout.

The app and the installer run with standard user privileges. The Windows UAC
administrator prompt appears only for:

- Installing the VTC USB driver

Open **App Options** at the bottom left to choose a language (Korean, English,
Japanese, Simplified Chinese, Traditional Chinese, Thai or German). Selecting
a language previews it immediately. **Save** keeps it for the next launch;
**Cancel**, Escape or clicking outside the popup restores the language that was
active before the popup opened. App Options also links to the user guide and
TOPST Community. The light or dark appearance follows the operating system
theme automatically.

For Linux, see [Building from source](#building-from-source).

## Basic usage

1. Start TOPST Imager.
2. Select the TOPST board you want to flash.
3. Select an official image or **Custom image**.
4. Follow the connection and boot mode instructions on screen.
5. Press **Start Flashing** to start writing the image.
6. Keep the board connected until the completion message appears.

On Linux, AI-G and VCP-G appear as `/dev/ttyUSB*` or `/dev/ttyACM*`.
Select the board's port on the boot-mode/COM screen. If the signed-in user
cannot read and write that device, press **Grant Temporary Access**, approve
the system authentication dialog, and then press **Start Flashing**. The app
removes the temporary access after the flashing operation ends or is canceled.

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
screen with **Retry**. The current implementation does not verify the catalog's
`sha256` value, so the trusted HTTPS host restriction is the package integrity
boundary in this version.

For both official packages and custom images, FWDN is run only from the
`tools/fwdn_*` files bundled with the app. For an official package, the
`boot-firmware` and supporting boot files inside the extracted package are
used. For a custom `.fai` or `.rom`, the boot files in the matching
`tools/fwdn_*` folder of the app are used.

Default and release builds load the OS catalog bundled in the application.
Development builds can use `--catalog-url` to download a JSON catalog only from
the same official host. A downloaded catalog is accepted only if every package
entry also uses an allowed official ZIP URL; a file-backed development catalog
is updated only after that validation succeeds.

Application and FWDN logs are written to the following location on Windows:

```text
%LOCALAPPDATA%\Telechips\TOPST Imager\logs\topst-imager.log
```

On Linux, the typical location is:

```text
~/.local/share/Telechips/TOPST Imager/logs/topst-imager.log
```

Each log file is up to 5 MB and the five previous logs are rotated and kept. A
flashing failure screen shows the process error type, the exit code and the
recent FWDN error context. From the error screen you can copy the details or
open the log folder directly.

## Building from source

TOPST Imager builds on **Windows 10/11 (x86_64)** and **Linux (x86_64)** from
the same CMake project. Linux arm64 is not supported because the bundled FWDN
executables are built for x86_64. The platform-specific parts are selected
automatically at configure time:

| Area | Windows | Linux |
| --- | --- | --- |
| USB / serial detection | SetupAPI (`WindowsDeviceBackend`) | sysfs (`LinuxDeviceBackend`) |
| Serial port passed to FWDN | COM number, for example `7` | Device node, for example `/dev/ttyUSB0` |
| FWDN executables | `tools/fwdn_*/fwdn_*.exe` plus `VtcUsbPort.dll` | `tools/fwdn_*/fwdn_*` (no extension) |
| Package extraction | `tar.exe` (bsdtar, built into Windows) | `bsdtar` or `unzip` |
| Device access | Bundled VTC driver for D3-G; COM ports use normal Windows access | D3-G uses a udev rule; AI-G/VCP-G can receive temporary per-device ACL access |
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

### Build on Linux x86_64

The steps below were verified on Ubuntu 22.04 with Qt 6.12.0 (GCC). Ubuntu 22.04
ships CMake 3.22, which is too old; install a newer one (`pip install cmake`
or the Kitware APT repository). Ubuntu 24.04 ships CMake 3.28.

1. Install the build dependencies (Debian/Ubuntu names):

   ```bash
   sudo apt-get install build-essential cmake ninja-build unzip acl pkexec \
       libgl1-mesa-dev libxkbcommon-dev libxkbcommon-x11-0 \
       libfontconfig1-dev libfreetype6-dev libdbus-1-3 libegl1 libxcb-cursor0
   ```

   `unzip` (or `bsdtar`) is needed at run time to unpack official images.
   The `pkexec` package provides the authorization helper, and `acl` provides
   `setfacl`; both are runtime requirements for the in-app **Grant Temporary
   Access** action. On older distributions that do not provide a separate
   `pkexec` package, install `policykit-1` instead.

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

#### Debian installer with bundled Qt

The existing tarball remains available. To additionally build a `.deb` that
includes the required Qt runtime, plugins and QML modules:

```bash
cmake -S . -B build/deb -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=~/Qt/6.12.0/gcc_64 \
    -DBUILD_TESTING=OFF -DTOPST_PACKAGE_DEB=ON
cmake --build build/deb --parallel
cpack --config build/deb/CPackConfig.cmake -B dist
sudo apt install ./dist/topst-imager_0.9.0~b_amd64.deb
topst-imager
```

The Debian package installs the application and Qt runtime under
`/opt/topst-imager`, with a launcher in `/usr/bin` and a desktop menu entry.
Qt SDK and Qt Creator are not needed on the target computer. `dpkg-shlibdeps`
records system library dependencies; unzip, ACL tools and `pkexec` are also
required. The package accepts `pkexec | policykit-1` so either package can
provide the authorization helper. Build on the oldest supported distribution
and verify on each target distribution: bundled Qt does not eliminate glibc or graphics compatibility
requirements. Debian packaging requires `dpkg-deb` and `dpkg-shlibdeps`.

#### Linux FWDN tools

The repository includes FWDN executables for Windows and Linux x86_64. Linux
uses the executables below, which are stored without a file extension and have
the executable bit set. The boot firmware and ROM files in these folders are
shared between platforms.

```text
tools/fwdn_d3/fwdn_d3     tools/fwdn_ai/fwdn_ai     tools/fwdn_vcp/fwdn_vcp
```

`tools/` is copied next to the binary at build time, and `cmake --install`/`cpack`
leave the Windows `*.exe` and `*.dll` files out of Linux packages. If an
executable is missing, the app reports the missing file when you select a custom
image or start flashing.

#### Linux device permissions

TOPST Imager and FWDN always run as the signed-in user. Do not start either
program with `sudo` and do not change a device node to world-writable mode.

AI-G and VCP-G enumerate as USB serial character devices named
`/dev/ttyUSB*` or `/dev/ttyACM*`. Their boot-mode/COM screens use this flow:

1. Select the port that belongs to the board.
2. If the selected port is already readable and writable, **Start Flashing**
   is available immediately.
3. Otherwise, choose **Grant Temporary Access** and approve the PolicyKit
   authentication dialog.
4. After access is verified, **Start Flashing** becomes available.

The permission operation accepts only existing character devices matching
`/dev/ttyUSB<number>` or `/dev/ttyACM<number>`. The app invokes the trusted,
root-owned system copies of `pkexec` and `setfacl` to add an ACL entry granting
read/write access only to the signed-in user's numeric UID. It does not grant
access to every user and does not execute FWDN as root.

The temporary ACL is removed after FWDN succeeds, fails or is canceled, and
when the user leaves the flashing screen. If the board is disconnected first,
the kernel removes its device node, including the ACL. This avoids a permanent
`dialout` group change and does not require signing out or restarting Linux.

Install the runtime helpers before starting the app:

```bash
sudo apt-get install pkexec acl
command -v pkexec setfacl
```

On older distributions without a separate `pkexec` package, install
`policykit-1` instead.

If `pkexec` or `setfacl` is missing, untrusted, or the authentication request
is canceled, TOPST Imager leaves **Start Flashing** unavailable and displays
the permission error. Fix the reported problem and choose **Grant Temporary
Access** again.

- D3-G uses a direct USB device (`140e:b201`) instead of a serial port.
  The Debian package installs `/usr/lib/udev/rules.d/70-topst-d3.rules` before
  the system's `73-seat-late.rules`. Its `uaccess` tag lets systemd-logind grant
  the active local desktop user read/write access whenever the board connects,
  including the USB re-enumeration after FWDN uploads its RAM loader.
  Imager and FWDN run as the signed-in user; D3-G has no temporary-access button.
  This rule applies to every D3-G with that VID/PID, independently of whether
  Imager is running. An SSH login alone does not receive desktop-seat access.

  Installation reloads the rules and applies them to connected D3-G devices.
  If access is missing, reconnect USB and press **Check Again**. Check that the
  package is installed and the user has an active local desktop session.
  Connect only one D3-G at a time because FWDN selects its own USB target.
  For a source/tarball installation, install `deploy/linux/70-topst-d3.rules`
  under `/usr/lib/udev/rules.d/`, reload udev rules and reconnect the board.

  `sudo dpkg -r topst-imager` and `sudo dpkg -P topst-imager` both remove the
  package-owned rule and reload udev. Removal also clears logind-managed named
  user ACLs on connected D3-G nodes previously tagged by this package, unless
  another rule still grants `uaccess`. Base permissions and named group ACLs
  are preserved. Close Imager before removing the package: existing open USB
  handles cannot be revoked by changing file permissions. Administrator rules
  under `/etc/udev/rules.d/` are never deleted.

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
| `TOPST_ENABLE_DEVELOPER_OPTIONS` | `OFF` | Enable `--live-qml`, `--simulate-device`, `--catalog-url`, `--os-list` and `--device-map`. Never enable for releases |

### Continuous integration

`.github/workflows/ci.yml` builds and tests on `windows-2022` and `ubuntu-24.04`
for every push and pull request and packages both the Linux x86_64 tarball and Debian installer.

### Windows release files

Install [Inno Setup 7](https://jrsoftware.org/isdl.php), then run:

```powershell
.\scripts\build-release.cmd
```

The output is created in the `release` folder.

| File | Purpose |
| --- | --- |
| `TOPST-Imager-<version>-Windows-x64-Setup.exe` | Installer for a user account |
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
- `FlashPreparationPage.qml`: D3-G driver and AI-G network preparation
- `FlashConnectionPage.qml`: D3-G/AI-G/VCP-G boot mode, device detection,
  serial-port selection and temporary Linux access
- `FlashProgressPage.qml`: download and image write progress
- `Sidebar.qml`, `SettingsPopup.qml`: shared navigation and options
- `Translations.js`: UI text in Korean, English, Japanese, Simplified Chinese,
  Traditional Chinese, Thai and German
- `AppSettings`: stores the language setting
- `AppSupport`: copies error details and opens the log folder, user guide and
  community page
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

The tests cover license policy, security policy, FWDN output parsing, QML
integration behavior and rejection of developer-only options in release-style
builds. They do not write to a real board, change the network configuration,
grant device access or install a driver. GitHub Actions runs the same CTest
configuration on Windows and Linux.

## Repository layout

```text
data/       Board and OS image catalog
deploy/     Windows executable manifest and resources
drivers/    Driver installer files provided with the app
images/     Logos and board guide images
installer/  Inno Setup installer definition and artwork
LICENSE.txt Consolidated project and third-party license notices and texts
qml/        User interface
scripts/    Release build scripts
src/        C++ source code
tests/      Regression tests
tools/      Per-board FWDN executables and boot firmware
```

`build`, `dist` and `release` are local build output and are excluded from Git.

## License

TOPST Imager source files carrying the SPDX identifier `LGPL-3.0-only` are
free software licensed under the GNU Lesser General Public License version 3
only.

```text
Copyright (C) 2026 Telechips Inc.
SPDX-License-Identifier: LGPL-3.0-only
```

See `LICENSE.txt` for the consolidated project license, third-party component
notices, complete license texts and upstream attribution records. Distributions
must install this file alongside the application.

The project license does not automatically relicense the prebuilt FWDN tools,
firmware, drivers, board images or downloaded operating-system images. Confirm
the applicable rights for those files before redistributing them.

## Before a public release

- Confirm the redistribution rights for the FWDN files in `tools` and the
  installer in `drivers/vtc`.
- Apply your organization's Windows code signing to the app, helpers and
  installer.
- Include the corresponding Qt source-code offer and all notices generated for
  the exact Qt and compiler runtime versions shipped in the release.

The bundled FWDN executables and the driver installer are not signed. Public
distribution without code signing may trigger Windows SmartScreen warnings.
