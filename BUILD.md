# Building JamesDSP

## Windows

### Requirements

- Windows x64 and Windows PowerShell 5.1 or later.
- Qt **5.15.2**, **msvc2019_64** kit (not MinGW).
- Visual Studio 2022 or Build Tools with **Desktop development with C++**,
  including the x64 MSVC tools and Windows SDK.
- Git, including recursively initialized submodules.

The scripts discover MSVC through Visual Studio Installer's `vswhere.exe`.
Pass `-QtDir` explicitly, or set `QTDIR`, `QT_ROOT_DIR`, or `Qt5_DIR` to the Qt
kit directory containing `bin/qmake.exe`.

### Build

Run from PowerShell:

```powershell
git clone --recurse-submodules https://github.com/MatyxCZ/jamesdsp-windows.git
cd jamesdsp-windows
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\meta\windows\Build.ps1 -QtDir "C:\Qt\5.15.2\msvc2019_64"
```

For an existing checkout, initialize dependencies with:

```powershell
git submodule update --init --recursive
```

By default, the build goes into `..\build` beside the checkout. The executable
is `..\build\src\release\jamesdsp.exe`. Use `-BuildDirectory` to choose another
shadow-build directory; do not build in the source directory.

### Package

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\meta\windows\Package.ps1 -QtDir "C:\Qt\5.15.2\msvc2019_64"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\meta\windows\Package-Source.ps1
```

The default output directory is `..\dist`:

- `JamesDSP-windows-x64.zip`: Release executable, Qt plugins/DLLs, app-local
  Microsoft C++ runtime, optional registration scripts, and license notices.
- `JamesDSP-windows-source.zip`: committed application sources, recursively
  pinned submodule sources, and `SOURCE_REVISION.txt`.

`Package.ps1` accepts `-BuildDirectory`; use the same directory passed to
`Build.ps1`. Both packaging scripts accept `-OutputDirectory`. Relative paths
are resolved from the current working directory.

Binary packaging uses a fresh temporary staging folder, not a copy of the build
tree. Extract the entire binary ZIP before running the application; see the
[installation and routing instructions](README.md#windows-installation).

**Source packaging exports Git commits, not working-tree edits.** Commit release
changes first and initialize submodules at their exact pinned revisions.
GitHub's automatic source archives omit submodule contents; distribute the
complete source ZIP alongside its matching binary. An extracted complete source
ZIP can be built with `Build.ps1` without Git/network access, but generating a
new source ZIP requires a Git checkout.

The patched LiquidEqualizerWidget is vendored from
[ThePBone/LiquidEqualizerWidget](https://github.com/ThePBone/LiquidEqualizerWidget)
commit `4cf30acf164026915e08ee0067ffe4753be3ace6`, with its GPL notices and MSVC
lifecycle/portability fixes retained. Other submodules retain their upstream pins.

### Regression tests

From the repository root in an **x64 Native Tools Command Prompt for VS 2022**:

```bat
cl.exe /nologo /std:c++17 /EHsc /W4 /Fe:"%TEMP%\WasapiDeviceSelectionTest.exe" /Fo:"%TEMP%\WasapiDeviceSelectionTest.obj" tests\WasapiDeviceSelectionTest.cpp
if errorlevel 1 exit /b 1
"%TEMP%\WasapiDeviceSelectionTest.exe"
```

The standalone device-selection test covers exact-ID precedence, stale-ID
recovery, missing devices, ambiguous names, and byte-exact Unicode metadata.

After building the Release DSP library, run the bundled high-pass regression
from the same prompt (replace `..\build` if you used `-BuildDirectory`):

```bat
cl.exe /nologo /std:c11 /MD /W4 /D_CRT_SECURE_NO_WARNINGS /DLIBJAMESDSP_PLUGIN /Fe:"%TEMP%\LiveprogHighpassTest.exe" /Fo:"%TEMP%\LiveprogHighpassTest.obj" tests\LiveprogHighpassTest.c ..\build\libjamesdsp\release\libjamesdsp.lib
if errorlevel 1 exit /b 1
"%TEMP%\LiveprogHighpassTest.exe"
```

This compiles the bundled script through the real EEL engine and checks DC
rejection, frequency response, finite output, and independent stereo state.
The [Windows workflow](.github/workflows/windows.yml) runs both regressions on
pushes and pull requests targeting `windows`.
CI passes `-OutputDirectory ./dist` to both packaging scripts so artifact uploads
use paths inside the checkout; local script defaults remain `..\dist`.

## Linux (inherited upstream backend)

These instructions describe the PipeWire build. Linux execution has not been
verified for this Windows fork. For maintained Linux packages and support, use
[Audio4Linux/JDSP4Linux](https://github.com/Audio4Linux/JDSP4Linux).
For the legacy PulseAudio backend, see [INSTALL_PULSE.md](INSTALL_PULSE.md).

### Install dependencies

**Debian/Ubuntu-based distros**

```bash
sudo apt install build-essential qt6-qpa-plugins libarchive-dev qt6-base-private-dev qtbase5-private-dev qt6-base-dev libqt6svg6-dev libglibmm-2.4-dev libglib2.0-dev libpipewire-0.3-dev qttools5-dev-tools libgl-dev
```

**Fedora 34**

```bash
sudo dnf install libarchive-devel qt6-qtbase-devel qt6-qtbase-private-devel qt6-qtsvg-devel glibmm24-devel glib2-devel pipewire-devel
```

**Arch Linux**

```bash
sudo pacman -S gcc make pkgconfig libarchive qt6-base qt6-svg glib2 glibmm pipewire
```

### Build application

Clone git repositories and submodules:

```bash
git clone --recursive https://github.com/Audio4Linux/JDSP4Linux
```

Prepare build environment

```bash
cd JDSP4Linux
mkdir build
cd build
```

Compile the app

> [!NOTE]  
> By specifing the `HEADLESS` flag, you can build JamesDSP as a pure CLI app without the GUI.
> `qmake ../JDSP4Linux.pro CONFIG+=HEADLESS`

```bash
qmake ../JDSP4Linux.pro
make -j4
```

> [!IMPORTANT]  
>
> On some distros like Ubuntu, `qmake6` instead of `qmake` should be used.

Execute compiled binary

```bash
./src/jamesdsp
```

### Optional: Manual installation + menu entry

Copy the binary to /usr/local/bin and set permissions

```bash
sudo cp src/jamesdsp /usr/local/bin
sudo chmod 755 /usr/local/bin/jamesdsp
```

Create a menu entry

```bash
sudo sh -c 'sudo cat <<EOT >> /usr/share/applications/jamesdsp.desktop
[Desktop Entry]
Name=JamesDSP
GenericName=Audio effect processor
Comment=JamesDSP for Linux
Keywords=equalizer;audio;effect
Categories=AudioVideo;Audio;
Exec=jamesdsp
Icon=/usr/share/pixmaps/jamesdsp.png
StartupNotify=false
Terminal=false
Type=Application
EOT'
```

Download icon

```bash
sudo wget -O /usr/share/pixmaps/jamesdsp.png https://raw.githubusercontent.com/Audio4Linux/JDSP4Linux/master/resources/icons/icon.png -q --show-progress
```
