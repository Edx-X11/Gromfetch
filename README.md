<img src="assets/banner.png" alt="E_DX banner" width="100%">

<div align="center">

**A tiny, fast system info tool written in C: Linux, macOS and Windows, one binary, no dependencies.**

A lightweight neofetch alternative for Linux, macOS and Windows: it shows your OS, kernel, uptime, CPU, cores, memory and every GPU the moment you open a terminal.

[![Latest release](https://img.shields.io/github/v/release/Edx-X11/Gromfetch?style=flat-square&color=d98a8f&label=release)](https://github.com/Edx-X11/Gromfetch/releases/latest)
[![Build (Linux, macOS and Windows)](https://img.shields.io/github/actions/workflow/status/Edx-X11/Gromfetch/build.yml?branch=main&style=flat-square&label=build)](https://github.com/Edx-X11/Gromfetch/actions/workflows/build.yml)
[![CMake](https://img.shields.io/github/actions/workflow/status/Edx-X11/Gromfetch/cmake-single-platform.yml?branch=main&style=flat-square&label=cmake)](https://github.com/Edx-X11/Gromfetch/actions/workflows/cmake-single-platform.yml)
[![Downloads](https://img.shields.io/github/downloads/Edx-X11/Gromfetch/total?style=flat-square&color=b88caa)](https://github.com/Edx-X11/Gromfetch/releases)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-8a8fb8?style=flat-square)](LICENSE)
![Platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20macOS%20%7C%20Windows-8fae8b?style=flat-square)

[Website](https://gromfetch.etworks.xyz/) · [Install](#-install) · [What it shows](#-what-it-shows) · [Windows Terminal](#-windows-terminal) · [Build from source](#-build-from-source) · [Troubleshooting](#-troubleshooting)

</div>

---

## ✨ About

`gromfetch` prints a quick summary of your machine (OS, kernel, uptime, CPU, cores, memory and every GPU) the moment you open a terminal. It's inspired by [Neofetch](https://github.com/dylanaraps/neofetch), but written in plain C, so it starts instantly and ships as a single small binary.

```text
------------------------------------------------
OS: Arch Linux x86_64
Kernel: 6.18.4-arch1-1
Uptime: 2 days 7 hours 33 minutes
CPU: AMD Ryzen 7 7800X3D 8-Core Processor
Cores: 8 (16 threads)
Memory: 31944 MB
GPU: NVIDIA Corporation AD107 [GeForce RTX 4060]
------------------------------------------------
```
<sub>Example output. Yours shows your own hardware.</sub>

- ⚡ **Instant.** Native C, no interpreter, no startup delay
- 🐧🍎🪟 **Linux, macOS and Windows** from one source file, with the same output on all three
- 📦 **Zero dependencies.** The Linux build is fully static, the Mac one runs on Apple silicon and Intel, and the Windows `.exe` needs no runtime
- 🎮 **Every GPU.** Shows CPU graphics *and* your graphics card, including a laptop's dGPU with no screen attached
- 🖱️ **One-click Windows install** with Windows Terminal integration and a matching colour scheme

---

## 📥 Install

### 🪟 Windows 10 / 11 (one click)

1. Download **[`gromfetch-windows-x86_64.zip`](https://github.com/Edx-X11/Gromfetch/releases/latest/download/gromfetch-windows-x86_64.zip)**
2. Unzip it
3. Double-click **`install.cmd`**

No admin rights needed. Open a new Windows Terminal tab and gromfetch greets you.

**Or one line in PowerShell:**

```powershell
irm https://github.com/Edx-X11/Gromfetch/releases/latest/download/install.ps1 | iex
```

Just want the program? Grab **[`gromfetch-windows-x86_64.exe`](https://github.com/Edx-X11/Gromfetch/releases/latest/download/gromfetch-windows-x86_64.exe)** and run it.

### 🍎 macOS 11 and newer (Apple silicon and Intel)

```bash
curl -LO https://github.com/Edx-X11/Gromfetch/releases/latest/download/gromfetch-macos.tar.gz
tar -xzf gromfetch-macos.tar.gz
sudo mkdir -p /usr/local/bin && sudo install -m755 gromfetch /usr/local/bin/gromfetch
gromfetch
```

To see it in every new terminal: `echo 'command -v gromfetch >/dev/null && gromfetch' >> ~/.zshrc`

### 🐧 Linux (any 64-bit distro)

```bash
curl -LO https://github.com/Edx-X11/Gromfetch/releases/latest/download/gromfetch-linux-x86_64.tar.gz
tar -xzf gromfetch-linux-x86_64.tar.gz
sudo install -m755 gromfetch /usr/local/bin/gromfetch
gromfetch
```

On a Raspberry Pi or another ARM computer, use `gromfetch-linux-arm64.tar.gz` instead.

The binary is statically linked, so it runs on Arch, Ubuntu, Fedora, Debian and the rest without needing matching libraries. For the GPU line, install `pciutils` (`lspci`) if your distro doesn't ship it.

**Show it every time you open a terminal:**

```bash
echo 'command -v gromfetch >/dev/null && gromfetch' >> ~/.bashrc   # bash
echo 'command -v gromfetch >/dev/null && gromfetch' >> ~/.zshrc    # zsh
```

### 🩸 Arch Linux with E_DX's install script

[**E_DX's Arch Install Script**](https://github.com/Edx-X11/E_DX-s-Arch-install-Script) builds gromfetch for you and sets it to run in every terminal, alongside a riced KDE Plasma desktop for gaming, VR and VRChat.

---

## 🔍 What it shows

| Line | Example | Linux source | macOS source | Windows source |
|---|---|---|---|---|
| **OS** | `Arch Linux x86_64` / `Windows 11 Pro 24H2 x86_64` | `/etc/os-release` | `sysctl` | Registry + `RtlGetVersion` |
| **Kernel** | `6.18.4-arch1-1` / `NT 10.0.26100` | `uname` | `uname` | `RtlGetVersion` |
| **Uptime** | `2 days 7 hours 33 minutes` | `/proc/uptime` | `sysctl` | `GetTickCount64` |
| **CPU** | `AMD Ryzen 7 7800X3D 8-Core Processor` | `/proc/cpuinfo` | `sysctl` | Registry |
| **Cores** | `8 (16 threads)` | `/proc/cpuinfo` | `sysctl` | `GetLogicalProcessorInformationEx` |
| **Memory** | `31944 MB` (total) | `sysconf` | `sysctl` | `GlobalMemoryStatusEx` |
| **GPU** | one line per GPU | `lspci` | IOKit | DXGI |

A few details worth knowing:

- **Windows 11** reports itself as "Windows 10" in the registry. gromfetch checks the build number and shows the right name.
- Windows' built-in **Microsoft Basic Render Driver** is hidden when a real GPU is present, and only shown in VMs with nothing else.
- ARM boards such as the Raspberry Pi don't give their CPU a name, so the board's own name is shown instead. If there's neither, it says `CPU: Unknown` and still counts the threads.
- An Intel build running on an Apple silicon Mac still says `arm64`, because that's what the Mac is.

---

## 💻 Windows Terminal

The one-click installer (`install.cmd` / `install.ps1`) does four things, all without admin rights:

| | What | Where |
|---|---|---|
| 1 | Installs `gromfetch.exe` | `%LOCALAPPDATA%\Programs\gromfetch` |
| 2 | Adds it to your **PATH** | your user PATH, so you can type `gromfetch` anywhere |
| 3 | Runs gromfetch when a **PowerShell tab** opens | your PowerShell profile(s) |
| 4 | Adds a **gromfetch profile** with a *Blood Moon* 🌕 colour scheme | a Windows Terminal [fragment](https://learn.microsoft.com/windows/terminal/json-fragment-extensions), so your own `settings.json` is never edited |

**Your settings are respected.** Step 3 is only done for PowerShell versions whose script policy already allows a profile to run. The installer never changes your execution policy. If it skips a version, it tells you, and the Windows Terminal profile from step 4 still works.

**Re-running** the installer updates gromfetch without adding duplicate lines.

### Uninstall

Double-click **`uninstall.cmd`** from the zip, or run:

```powershell
irm https://github.com/Edx-X11/Gromfetch/releases/latest/download/install.ps1 -OutFile $env:TEMP\gf.ps1; & $env:TEMP\gf.ps1 -Uninstall
```

This removes the program, the PATH entry, the startup line and the Windows Terminal profile.

---

## 🛠️ Build from source

### Linux and macOS

On a Mac you need Apple's command line tools (`xcode-select --install`) and CMake.

```bash
# Arch
sudo pacman -S --needed git cmake gcc pciutils
# Ubuntu / Debian
sudo apt install git cmake gcc pciutils
# Fedora
sudo dnf install git cmake gcc pciutils

git clone https://github.com/Edx-X11/Gromfetch
cd Gromfetch
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/gromfetch
```

No CMake? A single compiler call works too:

```bash
gcc -O2 -o gromfetch gromfetch.c                                                  # Linux
clang -O2 -framework IOKit -framework CoreFoundation -o gromfetch gromfetch.c    # macOS
```

`gromfetch --shell` prints a ready-made build-and-run script:

```bash
./gromfetch --shell > build.sh && sh build.sh
```

### Windows

With Visual Studio (Build Tools) and CMake installed, from a *Developer PowerShell*:

```powershell
git clone https://github.com/Edx-X11/Gromfetch
cd Gromfetch
cmake -B build -A x64
cmake --build build --config Release
.\build\Release\gromfetch.exe
```

The C runtime is bundled into the `.exe`, so it runs on machines without the Visual C++ redistributable.

### Tests

```bash
ctest --test-dir build        # checks gromfetch runs and prints its sections
```

---

## 🧯 Troubleshooting

<details>
<summary><b>Windows says "Windows protected your PC"</b></summary>

The files aren't code-signed, so SmartScreen warns about anything new from the internet. Click **More info → Run anyway** if you trust the release. Every release is built from this repository's source by GitHub Actions ([see the runs](https://github.com/Edx-X11/Gromfetch/actions/workflows/build.yml)).
</details>

<details>
<summary><b>gromfetch doesn't appear when I open PowerShell</b></summary>

The installer only adds the startup line where PowerShell is allowed to run your profile. Check with:

```powershell
Get-ExecutionPolicy
```

If it says `Restricted`, the installer left your profile alone. You can still use the **gromfetch** profile in the Windows Terminal tab dropdown, or type `gromfetch` yourself. Changing the policy is your call; see Microsoft's [about_Execution_Policies](https://learn.microsoft.com/powershell/module/microsoft.powershell.core/about/about_execution_policies).
</details>

<details>
<summary><b><code>gromfetch</code> isn't recognised right after installing</b></summary>

Terminals that were already open keep the old PATH. Open a new Windows Terminal window.
</details>

<details>
<summary><b>Linux shows <code>GPU: Unknown</code></b></summary>

gromfetch reads GPUs with `lspci`. Install `pciutils`: `sudo pacman -S pciutils` on Arch, `sudo apt install pciutils` on Ubuntu or Debian.
</details>

<details>
<summary><b>CMake fails with "Compatibility with CMake &lt; 3.5 has been removed"</b></summary>

That was gromfetch v1. Update to [v1.1 or newer](https://github.com/Edx-X11/Gromfetch/releases/latest), which supports CMake 4.
</details>

---

## 📜 Changelog

See the [releases page](https://github.com/Edx-X11/Gromfetch/releases) for full notes.

- **v1.2.1**: counts the cores of every processor on computers with more than one; the right memory on 32-bit Linux with more than 2 GB; no crash when built with strict `-std=c11`
- **v1.2**: **macOS**, for Apple silicon and Intel in one download; **Linux on ARM**, with the board's name on computers like the Raspberry Pi; other devices are no longer taken for GPUs on Linux; `gromfetch --version`
- **v1.1**: CPU line no longer repeats once per thread; shows distro name, cores + threads, every GPU and uptime in days; builds with CMake 4; **native Windows build** with a one-click Windows Terminal installer; automatic Linux + Windows release builds
- **v1**: first release

---

## 🤝 Contributing

Contributions are welcome! Open an [issue](https://github.com/Edx-X11/Gromfetch/issues) or a pull request. Every pull request is built and tested automatically on Linux, macOS and Windows, including the installer.

Ideas that would be great to have:

- 🎨 ASCII distro logos next to the info
- 📊 Memory *used* as well as total
- 🖥️ Display resolution and shell name

## 📄 License

GNU General Public License v3.0. See [LICENSE](LICENSE).

## 💬 Contact

Questions or feedback? Reach out at **[matt@etworks.xyz](mailto:matt@etworks.xyz)**.

![gromfetch screenshot](https://github.com/Edx-X11/Gromfetch/assets/142403504/b08e62a9-b4bf-466f-86e1-f548d746b497)

<div align="center"><sub>Made by <a href="https://github.com/Edx-X11">E_DX</a> · Enjoy using gromfetch! 🌕</sub></div>
