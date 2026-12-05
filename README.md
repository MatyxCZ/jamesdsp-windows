<h1 align="center">
  <img alt="JamesDSP icon" width="75" src="resources/icons/icon.png">
  <br>
  JamesDSP for Windows
</h1>
<p align="center">Experimental system-wide audio effects through WASAPI</p>
<p align="center">
  <a href="https://github.com/MatyxCZ/jamesdsp-windows/releases">
    <img alt="Windows prerelease" src="https://img.shields.io/github/v/release/MatyxCZ/jamesdsp-windows?include_prereleases">
  </a>
  <a href="https://github.com/MatyxCZ/jamesdsp-windows/actions/workflows/windows.yml">
    <img alt="Windows build" src="https://github.com/MatyxCZ/jamesdsp-windows/actions/workflows/windows.yml/badge.svg?branch=windows">
  </a>
  <a href="LICENSE">
    <img alt="GPLv3 license" src="https://img.shields.io/github/license/MatyxCZ/jamesdsp-windows">
  </a>
</p>

A native Windows port of [Audio4Linux/JDSP4Linux](https://github.com/Audio4Linux/JDSP4Linux),
built around James Fung's JamesDSP audio processing engine. It captures a selected
playback endpoint through WASAPI loopback, applies effects, and sends the result
to a different output device.

> [!WARNING]
> **Experimental proof of concept, not a stable audio driver.** Windows 10/11 x64
> is the target; testing to date has been on Windows 11 with VB-Cable. A separate
> virtual audio driver is required for the routing setup below. It is not bundled.

[Installation](#windows-installation) · [Audio routing](#audio-routing) ·
[Features](#features) · [Troubleshooting](#troubleshooting) ·
[CLI](#command-line-control) · [Building](BUILD.md) · [Credits](#credits)

<p align="center">
  <img alt="JamesDSP running on Windows" width="700" src="meta/windows/screenshot.png">
</p>

## Windows installation

1. Download `JamesDSP-windows-x64.zip` from
   [Releases](https://github.com/MatyxCZ/jamesdsp-windows/releases).
2. Extract the **entire ZIP** to a permanent folder. Keep the executable, Qt
   plugins, and DLLs together; the Qt and Microsoft C++ runtimes are included.
3. Launch `jamesdsp.exe` directly, or run `Install.cmd` to add this copy to your
   per-user Start Menu and Windows Search. Registration needs no administrator
   rights, does not move files, and does not change your startup preference.
4. Install [VB-Cable from VB-Audio](https://vb-audio.com/Cable/) separately, if you
   do not already have a virtual cable, then [configure audio routing](#audio-routing).

The package is unsigned; Windows may display a publisher or SmartScreen warning.
Opening JamesDSP again brings the existing tray instance to the foreground rather
than starting a second audio pipeline.

### Start at sign-in

Enable **Settings → Tray icon → Start in tray when signing in to Windows**.
This is per-user sign-in startup, not a boot service. Windows Startup Apps or Task
Manager can independently disable it.

Alternatively, from PowerShell in the extracted package folder:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Register-Application.ps1 -StartWithWindows
```

### Remove Windows integration or move the application

Close JamesDSP and run this from PowerShell in the extracted package folder:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Unregister-Application.ps1
```

This removes only Start Menu/startup integration pointing to this copy. Personal
settings and application files are not deleted. Before moving the application,
unregister the old location, move the folder, then run `Install.cmd` again.

## Audio routing

JamesDSP saves **two explicit playback endpoints**: a virtual input and a different
physical output. Neither selection follows Windows default-device changes.

1. In **Settings → Devices**, select **CABLE Input (VB-Audio Virtual Cable)** as
   the virtual input. Despite its name, this is a **playback** endpoint, not the
   recording endpoint named **CABLE Output**.
2. Select your physical headphones or speakers as JamesDSP's output. **Never use
   the same endpoint for both selections**; invalid routing is rejected to avoid
   feedback.
3. In Windows sound settings, route default playback, or just the apps you want
   processed, into **CABLE Input**. Apps playing to other endpoints bypass
   JamesDSP. JamesDSP does not change Windows defaults for you.
4. After changing device formats, choose **Relink audio pipeline** in the main
   window's three-dot menu. The Devices page also provides device refresh,
   routing help, and a shortcut to Windows sound settings.

### Saved devices and upgrades

Selections store both endpoint IDs and exact friendly names. A saved ID takes
precedence. If Windows recreates an endpoint with a new ID, JamesDSP recovers it
only when **exactly one active endpoint** matches the saved name, then saves the
new ID. Missing devices or ambiguous names require manual selection; it never
chooses an arbitrary replacement. If the device was also renamed, select it again.

**Upgrading from v0.2.0 or earlier:** select the virtual input once. Existing
output IDs remain usable, but reselect an output that disappeared before its
friendly name was saved. Effects, presets, and assets are retained.

### Windows limitations

- Capture includes the **whole selected playback-endpoint mix**. The Apps list is
  informational; per-app blocklisting/allowlisting is unsupported. Control which
  apps are processed through Windows routing instead.
- Automatic output selection is unsupported; choose both endpoints explicitly.
- Independently clocked endpoints can drift. Disconnects, sample-rate changes,
  sustained DSP overload, and preset loading can interrupt playback.
- Matching cable and headphone sample rates has helped in user testing, including
  **192000 Hz when both devices support it**. This is a workaround, not a required
  format or a guarantee of glitch-free playback. WASAPI sample-rate conversion is
  already requested by the render stream.

## Features

- Automatic bass boost and multiband dynamic range compression.
- Progenitor 2 reverberation, crossfeed, and multiband stereo widening.
- Interpolated FIR equalizer and arbitrary-response equalizer (GraphicEQ), with
  [AutoEQ](https://github.com/jaakkopasanen/AutoEq) integration requiring a network connection.
- Partitioned convolution supporting mono, stereo, and true-stereo (LL/LR/RL/RR)
  impulse responses.
- ViPER-DDC parametric equalization; create VDC files with
  [DDCToolbox](https://github.com/thepbone/DDCToolbox).
- Analog modeling with an aliasing-free even-harmonic generator, plus an output limiter.
- Live programmable DSP using [EEL2](https://github.com/james34602/EEL_CLI), including
  DSP functions and automatically generated parameter controls. The built-in
  editor offers syntax highlighting, basic completion, a code outline, console
  output, and inline error reporting.

## Troubleshooting

### No sound or unprocessed audio

Check both selections in **Settings → Devices**, then check the app's output in
Windows sound settings. It must play into the selected virtual playback endpoint,
not directly to your headphones. Confirm that JamesDSP's output is your physical
device and that neither device is disconnected or disabled.

If Windows reports a missing or ambiguous saved device, select it again manually.
After correcting routing or changing formats, use **Relink audio pipeline**.

### Stuttering or crackling

Try matching the virtual cable and physical output sample rates in Windows device
properties, then relink. Disable expensive effects such as convolution to check
whether DSP load contributes. A higher sample rate is not a universal fix;
independent device clocks and preset loading can still cause interruptions.

### Missing Windows Search entry

Run `Install.cmd` from the extracted package's permanent location. Windows Search
may take a moment to refresh. You can always launch `jamesdsp.exe` directly.

### Reporting a Windows issue

Use [this fork's issue tracker](https://github.com/MatyxCZ/jamesdsp-windows/issues),
not the upstream Linux tracker. Include your JamesDSP version, Windows version,
selected input/output names and formats, routing setup, and steps to reproduce.
For preset-specific problems, attach the exact preset and identify any required
impulse response, VDC file, or script.

## Command-line control

Run commands from PowerShell in the application folder. Windows uses local named
pipes for IPC; D-Bus instructions apply only to Linux.

```powershell
.\jamesdsp.exe --help
.\jamesdsp.exe --is-connected
.\jamesdsp.exe --status
.\jamesdsp.exe --list-devices
.\jamesdsp.exe --list-keys
.\jamesdsp.exe --get reverb_enable
.\jamesdsp.exe --list-presets
```

To change settings or relink a running pipeline:

```powershell
.\jamesdsp.exe --set reverb_enable=true
.\jamesdsp.exe --load-preset "My preset"
.\jamesdsp.exe --relink
```

Use `--help` for the complete, current command list, including preset saving,
deletion, and route-aware preset rules. `--is-connected` returns exit code 1 when
no instance is active. Configuration and preset operations can fall back to disk
when the app is offline; status, device enumeration, and relinking need a running
instance. Run one command per invocation.

## Building and repository layout

See **[BUILD.md](BUILD.md#windows)** for toolchain requirements, build/package
commands, and the device-selection/high-pass regressions. Windows uses Qt
**5.15.2 msvc2019_64**. Release downloads include a complete source ZIP with pinned
submodules; GitHub's automatic source archives do not include those dependencies.

- `src/` — application, UI, and WASAPI/PipeWire/PulseAudio backends.
- `libjamesdsp/` — DSP engine and integration.
- `3rdparty/` and `src/subprojects/` — bundled dependencies and submodules.
- `meta/windows/` — Windows build, packaging, registration, and license notices.
- `tests/` — WASAPI device-selection and liveprog high-pass regressions.
- `.github/workflows/windows.yml` — Windows build and release-artifact workflow.

This fork incorporates upstream commit
[`3b92457078f4b3943393b392d9f321dfda2424f8`](https://github.com/Audio4Linux/JDSP4Linux/commit/3b92457078f4b3943393b392d9f321dfda2424f8).
The latest update adds Linux-backend denormal protection (already present in
WASAPI), the `CorredHRTF_Surround2_Wet64.wav` impulse response, and an updated
high-pass script. Both assets are bundled in the Windows executable. The high-pass
script retains the upstream 10–20000 Hz controls, adapted to JamesDSP's EEL syntax
with independent left/right filter state. Existing custom scripts are not
overwritten during normal asset extraction.

## Linux upstream

For Linux packages, installation, D-Bus API documentation, and Linux support, use
**[Audio4Linux/JDSP4Linux](https://github.com/Audio4Linux/JDSP4Linux)**. The inherited
Linux backends and build instructions remain in this repository:
[PipeWire](BUILD.md#linux-inherited-upstream-backend) and
[legacy PulseAudio](INSTALL_PULSE.md). Linux execution has not been verified for
this Windows fork. Linux default-device advice does **not** apply to the Windows
virtual-cable routing described above.

## Credits

- [James Fung (@james34602)](https://github.com/james34602) — original
  [JamesDSP](https://github.com/james34602/JamesDSPManager) and `libjamesdsp`.
- [Tim Schneeberger (@thepbone)](https://github.com/thepbone) and
  [JDSP4Linux contributors](https://github.com/Audio4Linux/JDSP4Linux/graphs/contributors)
  — Linux application and UI on which this port is based.
- [@MatyxCZ](https://github.com/MatyxCZ) — Windows port.
- [Wellington Wallace](https://github.com/wwmm) —
  [EasyEffects](https://github.com/wwmm/EasyEffects), the basis for the inherited
  PipeWire/PulseAudio implementation.
- [@yochananmarqos](https://github.com/yochananmarqos) — upstream AUR packages;
  [@theAeon](https://github.com/theAeon) — upstream RPM packages.

### Translations

Translations are maintained on [Crowdin](https://crowdin.com/project/jdsp4linux).
Thanks to the upstream translators: Tim Schneeberger (ThePBone), Kauã Azevedo
(Kazevic), Camellan, Katie Frogs (KatieFrogs), catvinyl, Choi Jun Hyeong (Gokwu),
bl4rnk, Andrei Stepanov (adem4ik), Dávid László (ldavid8000), HoleHolo, 同福客栈跑堂蘸糖
(tfkzptzt), unsignedchar (unsignedchar256), Yuletsi Lara Maceo (Yuletsi), Gabriel
Cabrera Davila (mefsaal), NullPointerException (seqfault), mariachini, token0,
Regu_Miabyss, Gustavo Kureck Piccoli (gkpiccoli), Noob Zhang (zhanghua000),
Etienne C. (etiennec78), kanium, Oliver Tzeng (olivertzeng), AnClark Liu (AnClark),
Bruh (deproocho), so1ar, Inche Hwang (coldified_), NguyenTrungKien (SubaruLenz),
Dr. Alejandro Ruiz Bernés (abernes), James Fung (james34602), and Loc Huynh (loccun).

## License

[GNU General Public License v3.0](LICENSE). Original component licenses and
copyright notices remain applicable. The project includes
[Papirus icons](https://github.com/PapirusDevelopmentTeam/papirus-icon-theme)
under GPLv3.

Windows packages include third-party notices under `licenses/`; see
[`meta/windows/NOTICE.txt`](meta/windows/NOTICE.txt) for component and redistribution
details. Distribute complete corresponding source alongside matching binaries.
The software is provided without warranty; see `LICENSE` for the full terms.
