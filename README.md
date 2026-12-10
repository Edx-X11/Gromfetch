[![CMake on a single platform](https://github.com/Edx-X11/Gromfetch/actions/workflows/cmake-single-platform.yml/badge.svg)](https://github.com/Edx-X11/Gromfetch/actions/workflows/cmake-single-platform.yml)
# gromfetch

`gromfetch` is a command-line tool written in C that displays system information, including details about the operating system, CPU, memory, GPU, and uptime. It is inspired by the popular tool Neofetch.

## Windows (Windows Terminal)

gromfetch also runs natively on Windows 10 and 11.

**One click:** download `gromfetch-windows-x86_64.zip` from the [latest release](https://github.com/Edx-X11/Gromfetch/releases/latest), unzip it and double-click **`install.cmd`**. No admin needed. It:

- installs `gromfetch.exe` to `%LOCALAPPDATA%\Programs\gromfetch` and adds it to your PATH
- shows gromfetch whenever a new PowerShell tab opens (only for PowerShell versions whose script policy allows a profile; it never changes the policy)
- adds a **gromfetch** profile with a *Blood Moon* colour scheme to Windows Terminal

**Or one line in PowerShell:**

```powershell
irm https://github.com/Edx-X11/Gromfetch/releases/latest/download/install.ps1 | iex
```

To remove everything, double-click **`uninstall.cmd`**.

Windows may warn that the files came from the internet (they aren't code-signed); choose *More info > Run anyway* if you trust the release.

## Usage

1. Clone the repository to your local machine:

  git clone https://github.com/Edx-X11/Gromfetch


Build the executable:
cd gromfetch
mkdir build
cd build
cmake ..
make

Run gromfetch:
./gromfetch


This will display information about your system, including OS, CPU, memory, GPU, and uptime.

Customization
Feel free to modify the code to add more features, change the formatting, or customize the behavior to suit your preferences.

Inspired by Neofetch
gromfetch is inspired by Neofetch, a popular system information tool written in Bash. While gromfetch offers similar functionality, it is implemented in C, providing an opportunity for customization and learning.

License
This project is licensed under the GNU GENERAL PUBLIC LICENSE.

Contributing
Contributions are welcome! If you find any issues or want to add improvements, please create a pull request.



Contact
For any questions or feedback, you can reach out to me at matthewlewis2@proton.me.

Enjoy using gromfetch!

![image](https://github.com/Edx-X11/Gromfetch/assets/142403504/b08e62a9-b4bf-466f-86e1-f548d746b497)


Install Required Dependencies:
Arch Linux:
sudo pacman -Syu     # Update system packages
sudo pacman -S git cmake gcc

Ubuntu:
sudo apt update
sudo apt install git cmake gcc

it should run on any linux distro without error. 
