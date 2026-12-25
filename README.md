<div align="center">

**English** · [Русский](README.ru.md) · [Українська](README.uk.md) · [Ελληνικά](README.el.md)

<img src="media/logo.png" width="96" alt="">

# CipherSort

**Puts your lists in order and locks files with a password.**

![C++17](https://img.shields.io/badge/C%2B%2B17-2b9c63?style=flat-square&labelColor=0c1614)
![Qt 6 Quick](https://img.shields.io/badge/Qt_6-Quick-2b9c63?style=flat-square&labelColor=0c1614)
![libsodium](https://img.shields.io/badge/libsodium-2b9c63?style=flat-square&labelColor=0c1614)
![Argon2id + XChaCha20-Poly1305](https://img.shields.io/badge/Argon2id-XChaCha20--Poly1305-2b9c63?style=flat-square&labelColor=0c1614)
![Linux | Windows | macOS](https://img.shields.io/badge/Linux_|_Windows_|_macOS-2b9c63?style=flat-square&labelColor=0c1614)

<img src="media/en/demo.webp" width="100%" alt="Lines fly to their places, then the text turns into the bytes of an encrypted file">

[Video: how it grew from version 1.0 to 3.0](media/en/demo.mp4) · the lists and passwords in the videos and pictures are invented

**[Download for Linux, Windows or macOS](https://github.com/LoPHarp/CipherSort/releases/latest)**

</div>

## Why

A list of links, games or codes grows until nobody finds anything in it, and some of it should not be readable by whoever opens the file. CipherSort does both jobs: it puts the list in order, showing the result before anything changes, and locks the file with a password.

## What is new in version 3

| Was (2.0) | Now (3.0) |
|---|---|
| RC4 and XOR without a salt | **Argon2id and XChaCha20-Poly1305** from libsodium, damage and tampering are found |
| Text files in a table | **Any file**: lists in an editor, photos and archives in batches |
| The result of sorting in the table | **A preview** shows where every line will go, then the lines **fly** there |
| Russian only | **Four languages**: English, Russian, Ukrainian and Greek |
| A plain Qt Widgets window | **A new interface** in Qt Quick with animations, sized with Ctrl and plus or minus |
| A ready program for Windows | **Linux, Windows and macOS**, and a command line twin |

## Three versions

| Version | What it was |
|---|---|
| 1.0 | a console program ([code](https://github.com/LoPHarp/CipherSort/tree/v1.0-console-legacy)) |
| 2.0 | the first window, Qt Widgets, Russian ([release](https://github.com/LoPHarp/CipherSort/releases/tag/v2.0.0)) |
| 3.0 | rebuilt from scratch ([release](https://github.com/LoPHarp/CipherSort/releases/latest)) |

## What it can do

### Sorting that shows the result first

<img src="media/en/sorting.webp" width="100%" alt="Sorting that shows the result first">

* Two independent choices: how to gather lines into groups (first N characters, first letter, site of the link, column, length, identical lines) and how to order them inside a group (alphabet, number, date, length, original, random).
* Numbers inside words are compared as numbers: `file2` stands before `file10`.
* Copies can stay, go away or move to the end. "The same" can mean exactly equal, equal without letter case, or the same page: `youtu.be/ID` and `youtube.com/watch?v=ID&feature=share` are one video.
* 200 000 lines take about half a second. Ctrl+Z takes any step back.

### Encryption of files of any kind

<img src="media/en/protection.webp" width="100%" alt="Encryption of files of any kind">

* A file can be encrypted in place or as a copy, and the encryption taken off again.
* A text list can hide only some of its lines: the file stays an ordinary text file, the chosen lines turn into cipher.
* A password can be made of random words or characters; the meter counts how long guessing would take. A key file can be the second secret.
* Open encrypted files lock themselves after a few idle minutes.

### Work with links

<img src="media/en/links.webp" width="100%" alt="Work with links">

* Counts them by site, selects all lines of one site, removes tracking tags, opens the chosen ones with a pause between tabs, in a private window if you want.

**And the rest:** tabs, history of steps, search and replace with regular expressions, line edits (trim, case, numbering, joining), encodings UTF-8, UTF-16 and Windows-1251, keyboard shortcuts.

## How files are protected

| | |
|---|---|
| Password to key | Argon2id, 256 MiB of memory for every guess by default (64 MiB and 1 GiB are the other choices) |
| Encryption | XChaCha20-Poly1305 in a stream of 64 KiB blocks |
| Damage or tampering | found in every block, also a missing, repeated or swapped one |
| Original name, size and date | encrypted too |
| Code | [libsodium](https://doc.libsodium.org), no home-made cryptography |

The format is described byte by byte in [docs/FORMAT.md](docs/FORMAT.md). `tests/check_format.py` is an independent reader in Python: files open without CipherSort.

What to keep in mind:

* A forgotten password cannot be recovered. There is no back door.
* Nobody has audited this program from outside yet.
* "Delete the open file" removes it from the folder. On an SSD or in cloud backups old bytes may live on.
* The program wipes keys from memory when it is done with them. The interface library keeps its own copies of typed text, and those cannot be wiped for sure.

### Files of versions 1 and 2

They open, and saving moves them to the new format. The old protection was weak: RC4 and XOR without a salt, with a known header that gave away the first characters of the password. **Please encrypt those files again with a new password.**

## Download and run

Ready programs are on the [Releases](https://github.com/LoPHarp/CipherSort/releases) page, Qt is inside. Unpack and start `bin/ciphersort` (`bin\ciphersort.exe` on Windows, `ciphersort.app` on macOS). If Windows says that MSVCP140.dll is missing, run `bin/vc_redist.x64.exe` from the same folder. Windows and macOS warn about programs without a paid signature: "More info, Run anyway" on Windows, "System Settings, Privacy & Security, Open Anyway" on macOS.

## Build it yourself

CMake 3.21, a C++17 compiler and Qt 6.8 or newer (Core, Concurrent, Quick, Quick Controls, Shader Tools). libsodium is taken from the system, or built from source if there is none.

```bash
git clone https://github.com/LoPHarp/CipherSort.git
cd CipherSort
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## Command line

```bash
ciphersort-cli encrypt photo.jpg notes.txt       # makes photo.jpg.csort and notes.txt.csort
ciphersort-cli decrypt photo.jpg.csort
ciphersort-cli info photo.jpg.csort              # what is known without the password
ciphersort-cli sort links.txt --group site --headers --duplicates remove --same link
cat names.txt | ciphersort-cli sort > sorted.txt
```

The password is asked without showing it, or read from a file with `--password-file`.

## Inside the code

```
src/core    sorting, links, encryption. No interface, covered by tests
src/app     documents, history, tools and the interface in src/app/qml
src/cli     the command line twin
tests       unit tests and a test that clicks and types in the real window
tools       draws the pictures and the video of version 3 from made-up lists
```

Fonts: [Tektur](https://github.com/hyvyys/Tektur) and [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) (OFL). Icons: [Codicons](https://github.com/microsoft/vscode-codicons) (CC BY 4.0).
