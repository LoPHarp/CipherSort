<img src="assets/icons/ciphersort-128.png" width="96" alt="CipherSort icon">

# CipherSort 3

Puts lists in order and locks files with a password. A desktop app in C++17 and Qt 6 for Linux, Windows and macOS, with a command line twin.

**[Download version 3](https://github.com/LoPHarp/CipherSort/releases/latest)** for Linux, Windows or macOS. Qt is already inside.

[Русская версия](README.ru.md) · by [LoPHarp](https://github.com/LoPHarp)

![Sorting, then encryption](docs/images/wave.webp)

## What it does

**Sorts text lists and shows the result first.** Every line gets a thread from its old place to the new one, so you see what will happen before you press the button. Then the lines fly to their places. Ctrl+Z takes any step back.

![Sorting preview](docs/images/sorting.webp)

* Two independent choices: how to gather lines into groups (first N characters, first letter, site of the link, column, length, identical lines) and how to order them inside a group (alphabet, number, date, length, original, random).
* Numbers inside words are compared as numbers: `file2` stands before `file10`.
* Copies can stay, go away, or move to the end. "The same" can mean exactly equal, equal without letter case, or the same page: `youtu.be/ID` and `youtube.com/watch?v=ID&feature=share` are one video.
* 200 000 lines take about half a second.

**Encrypts files of any kind.** Lists open in the editor and stay encrypted on disk. Photos, archives and documents go in batches.

![Protection panel](docs/images/protection.webp)

* A text list can hide only some of its lines: the file stays an ordinary text file, the chosen lines turn into cipher.
* An encrypted file can be copied as text and sent in a chat.
* A password can be made of random words or characters. The meter counts how long guessing would take on a hundred strong video cards.
* A key file can be the second secret, next to the password.
* Open encrypted files lock themselves after a few idle minutes.

**Works with links.** Counts them by site, selects all lines of one site, removes tracking tags, opens the chosen ones with a pause between tabs, in a private window if you want.

![Links](docs/images/links.webp)

**Your size and your file:** Ctrl with plus, minus or the wheel sizes the whole interface. A file can be encrypted in place, and the encryption taken off again.

**And the rest:** tabs, history of steps, search and replace with regular expressions, line edits (trim, case, numbering, joining), encodings UTF-8, UTF-16 and Windows-1251, Russian, Ukrainian, English and Greek interface, a full set of keyboard shortcuts.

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
* "Delete the open file" removes it from the folder. On an SSD or in cloud backups, old bytes may live on. Keep secrets encrypted from the start.
* The program wipes keys from memory when it is done with them. The interface library keeps its own copies of typed text, and those cannot be wiped for sure.

### Files of versions 1 and 2

They open, and saving moves them to the new format. The old protection was weak: RC4 and XOR without a salt, with a known header that gave away the first characters of the password. **Please encrypt those files again with a new password.**

## Build

Ready programs are on the [Releases](https://github.com/LoPHarp/CipherSort/releases) page. Unpack and start `bin/ciphersort` (`bin\ciphersort.exe` on Windows, `ciphersort.app` on macOS). If Windows says that MSVCP140.dll is missing, run `bin/vc_redist.x64.exe` from the same folder. Windows and macOS warn about programs without a paid signature: "More info, Run anyway" on Windows, "System Settings, Privacy & Security, Open Anyway" on macOS.

To build it yourself you need CMake 3.21, a C++17 compiler and Qt 6.8 or newer (Core, Concurrent, Quick, Quick Controls, Shader Tools). libsodium is taken from the system, or built from source if there is none.

```bash
git clone https://github.com/LoPHarp/CipherSort.git
cd CipherSort
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

In Qt Creator open `CMakeLists.txt` and press Run.

## Command line

```bash
ciphersort-cli encrypt photo.jpg notes.txt       # makes photo.jpg.csort and notes.txt.csort
ciphersort-cli decrypt photo.jpg.csort
ciphersort-cli info photo.jpg.csort              # what is known without the password
ciphersort-cli sort links.txt --group site --headers --duplicates remove --same link
cat names.txt | ciphersort-cli sort > sorted.txt
```

The password is asked without showing it, or read from a file with `--password-file`.

## Three versions

| Version | What it was |
|---|---|
| 1.0 | a console program ([code](https://github.com/LoPHarp/CipherSort/tree/v1.0-console-legacy)) |
| 2.0 | the first window, Qt Widgets ([release](https://github.com/LoPHarp/CipherSort/releases/tag/v2.0.0)) |
| 3.0 | new interface in Qt Quick, modern encryption, animations, four languages |

## Where things are

```
src/core    sorting, links, encryption. No interface, covered by tests
src/app     documents, history, tools and the interface in src/app/qml
src/cli     the command line twin
tests       unit tests and a test that clicks and types in the real window
tools       draws the pictures and the film above from made-up lists
```

Fonts: [Tektur](https://github.com/hyvyys/Tektur) and [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) (OFL). Icons: [Codicons](https://github.com/microsoft/vscode-codicons) (CC BY 4.0).
