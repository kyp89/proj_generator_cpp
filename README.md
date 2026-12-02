# ProjGenCpp – C++ project generator

A command-line tool that creates a ready-to-build CMake-based C++ project skeleton:
directory structure, `CMakeLists.txt`, VS Code configuration (`launch.json`, `tasks.json`),
`.gitignore` and a sample `main.cpp`. Optionally it adds dependencies
(SDL3, raylib, JSON, HTTP, ZIP) that are downloaded automatically via `FetchContent`, and
bundled helper libraries for raylib games: translations (`--useI18N`) and gamepad/keyboard
input actions (`--useGAMEPAD`).

## Requirements

- CMake ≥ 3.26
- A C++17 compiler (the project is set up for MinGW-w64 / `MinGW Makefiles`)
- Git (needed by `FetchContent` to download dependencies)
- Internet access on the first configure of a generated project with dependencies

## Building the generator

```sh
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Release build (into a separate directory):

```sh
cmake -B build-release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

After the build, the `templates/` directory is copied next to `ProjGenCpp.exe` automatically.
The generator always looks for templates in the directory containing the exe, so it can be run
from anywhere. If you move the exe, move the `templates/` directory along with it.

In VS Code there are two launch configurations: **Debug app** and **build_release**
(builds the Release version into `build-release/` and runs it).

## Usage

```sh
ProjGenCpp --projectName <name> [options]
```

Running without arguments, or with `--help` / `-h`, prints the list of options.

| Option | Description | Default |
|---|---|---|
| `--projectName <name>` | Project name (also the main CMake target) | `MyNewProject` |
| `--projectPath <path>` | Directory in which the project folder is created | current directory |
| `--projectType <app\|lib>` | `app` – application, `lib` – library + test executable | `app` |
| `--useSDL yes` | Add SDL3 | – |
| `--useRAYLIB yes` | Add raylib | – |
| `--versionRAYLIB <tag>` | raylib version (git tag, e.g. `5.5`, `6.0`) | `6.2` |
| `--useJSON yes` | Add nlohmann/json | – |
| `--useHTTP yes` | Add cpr (HTTP/HTTPS requests) | – |
| `--useZIP yes` | Add kuba--/zip (ZIP compression/extraction) | – |
| `--useI18N yes` | Add the `Translations` library (JSON language files); enables `--useJSON` | – |
| `--useGAMEPAD yes` | Add `RayLibGamePadLib` (keyboard / mouse / Xbox & PlayStation pads mapped to actions); enables `--useRAYLIB` | – |
| `--overwrite yes` | Remove the existing project folder and generate it again | – |
| `--help`, `-h` | Show help | – |

Without `--overwrite yes` the generator does not touch an existing project; it prints a message
and exits.

### Examples

Plain application:

```sh
ProjGenCpp --projectName MyApp --projectPath D:/Projects
```

raylib game:

```sh
ProjGenCpp --projectName MyGame --useRAYLIB yes
ProjGenCpp --projectName MyGame --useRAYLIB yes --versionRAYLIB 5.5
```

raylib game with translations and gamepad support:

```sh
ProjGenCpp --projectName MyGame --useRAYLIB yes --useI18N yes --useGAMEPAD yes
```

Library using JSON and HTTP:

```sh
ProjGenCpp --projectName MyLib --projectType lib --useJSON yes --useHTTP yes
```

## Generated project

```
<name>/
├── .vscode/
│   ├── launch.json      # debugs build/<name>.exe (raylib: + Release Windows / Linux / Web)
│   └── tasks.json       # CMake Configure + Build (Debug)
├── assets/              # --useI18N: lang/*.json (+ fonts/ for raylib)
├── scripts/             # raylib: emsdk.bat (runs Emscripten commands on Windows)
├── libs/                # --useI18N: Translations/, --useGAMEPAD: RayLibGamePadLib/
├── include/
├── src/
├── tests/
│   └── main.cpp
├── .gitignore
└── CMakeLists.txt
```

Build it with:

```sh
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

or press F5 in VS Code (the **Debug app** configuration builds the project first).

### raylib projects – Windows, Linux and Web builds

With `--useRAYLIB` (or `--useGAMEPAD`) the generated `.vscode/launch.json` has four configurations,
each of which builds the project before running it:

| Configuration | Build directory | Notes |
|---|---|---|
| **Debug (Windows)** | `build/` | MinGW, Debug, with console |
| **Release (Windows)** | `build-release/` | MinGW, Release, no console window (`-mwindows`) |
| **Release (Linux)** | `build-linux/` | Use it on Linux or in VS Code opened through *WSL: Reopen Folder in WSL*. From plain Windows, the task **Run Release (Linux via WSL)** builds and runs it through WSL (WSLg shows the window). |
| **Release (Web)** | `build-web/` | Needs [Emscripten (emsdk)](https://emscripten.org/docs/getting_started/downloads.html). On Windows the tasks call it through `scripts\emsdk.bat`, which loads emsdk from the `EMSDK` environment variable (default `D:\tools\emsdk`), so emsdk does not have to be in `PATH`. On Linux, source `emsdk_env.sh` first. Builds with `emcmake`, serves `build-web/` with `emrun` on `http://localhost:8080` and opens `<name>.html` in Edge. |

Manual commands:

```sh
# Linux (natively or inside WSL; needs: build-essential cmake libx11-dev libxrandr-dev
#        libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev)
cmake -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux --parallel

# Web (Linux: after `source <emsdk>/emsdk_env.sh`)
emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
emrun --port 8080 build-web/<name>.html

# Web (Windows, through the wrapper)
scripts\emsdk.bat emcmake cmake -B build-web -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
scripts\emsdk.bat cmake --build build-web
scripts\emsdk.bat emrun --port 8080 build-web/<name>.html
```

For the Web build the `assets/` directory is embedded with `--preload-file`, and `-sASYNCIFY` lets
the usual `while (!WindowShouldClose())` loop run in the browser. On Windows and Linux `assets/`
is copied next to the executable after each build.

### Translations (`--useI18N`)

Adds the `Translations` library in `libs/Translations/` (depends on nlohmann/json) and sample
language files:

```
assets/lang/en.json, assets/lang/pl.json
assets/fonts/FiraSans-Regular.ttf  (raylib projects only, SIL Open Font License - OFL.txt)
```

Language files can be nested; keys are joined with dots. `{name}` placeholders are replaced with
arguments:

```json
{ "menu": { "start": "Rozpocznij grę" }, "hud": { "score": "Wynik: {points}" } }
```

```cpp
#include "Translations.hpp"

i18n::Translator& lang = i18n::get();
lang.setDirectory("assets/lang");
lang.setLanguage("pl");                       // missing keys fall back to "en"
lang.tr("menu.start");                        // "Rozpocznij grę"
lang.tr("hud.score", {{"points", "10"}});     // "Wynik: 10"
lang.getAvailableLanguages();                 // {"en", "pl"} - every *.json in the directory
```

A missing key returns the key itself and prints a warning once. To add a language, drop another
`<code>.json` into `assets/lang/`.

raylib's default font has no Polish (and most non-ASCII) characters, so the sample `main.cpp`
loads a TTF font with exactly the characters used in all language files:

```cpp
std::vector<int> cp = lang.collectCodepoints();
Font font = LoadFontEx("assets/fonts/FiraSans-Regular.ttf", 32, cp.data(), (int)cp.size());
DrawTextEx(font, lang.tr("menu.start").c_str(), {40, 40}, 32, 1, DARKGRAY);
```

### Gamepad (`--useGAMEPAD`)

Adds [RayLibGamePadLib](../RayLibGamePadLib) in `libs/RayLibGamePadLib/`: named actions bound to
keys, mouse buttons/wheel, gamepad buttons and sticks/triggers. Xbox and PlayStation pads use the
same raylib button layout (`GAMEPAD_BUTTON_RIGHT_FACE_DOWN` = A on Xbox = Cross on PlayStation),
so one set of bindings works for both. The sample `main.cpp` moves a circle with WASD / arrows /
D-pad / left stick.

```cpp
#include "RayLibGamePadLib.hpp"

rgp::InputMap input;
input.bindKey("jump", KEY_SPACE).bindGamepadButton("jump", GAMEPAD_BUTTON_RIGHT_FACE_DOWN);

while (!WindowShouldClose()) {
    input.update();
    if (input.isActionJustPressed("jump")) { /* ... */ }
}
```

The library sources are a copy kept in `templates/GAMEPAD/RayLibGamePadLib/`. After changing the
original project, copy `include/RayLibGamePadLib.hpp` and `src/RayLibGamePadLib.cpp` there again.

### `app` type (default)

A single target: the `<name>` executable built from `tests/main.cpp`.
Dependencies are linked to it as `PRIVATE`.

### `lib` type

- A `<name>Lib` library built from `src/<name>.cpp`, with `include/` as a public include directory.
- Sample `include/<name>.hpp` and `src/<name>.cpp` files with a `helloFromLibrary()` function.
- A `<name>` test executable (from `tests/main.cpp`) that links the library.
- Dependencies (SDL, raylib, JSON, HTTP, ZIP) are linked to the library as `PUBLIC`,
  so the test executable and any other consumer of the library get them automatically.

## Available dependencies

| Flag | Library | Version | CMake target | Header |
|---|---|---|---|---|
| `--useSDL` | [SDL3](https://github.com/libsdl-org/SDL) | 3.2.14 | `SDL3::SDL3` | `<SDL3/SDL.h>` |
| `--useRAYLIB` | [raylib](https://github.com/raysan5/raylib) | 6.2 (configurable via `--versionRAYLIB`) | `raylib` | `<raylib.h>` |
| `--useJSON` | [nlohmann/json](https://github.com/nlohmann/json) | 3.12.0 | `nlohmann_json::nlohmann_json` | `<nlohmann/json.hpp>` |
| `--useHTTP` | [cpr](https://github.com/libcpr/cpr) | 1.11.2 | `cpr::cpr` | `<cpr/cpr.h>` |
| `--useZIP` | [kuba--/zip](https://github.com/kuba--/zip) | 0.3.9 | `zip::zip` | `<zip.h>` |

Notes:

- **SDL3** is built as a shared library; on Windows `SDL3.dll` is copied next to the exe after
  the build.
- **SDL / raylib** – with these flags `tests/main.cpp` contains a sample window instead of
  "Hello world". If both are given, the SDL sample is used.
- **cpr** builds libcurl from source, so the first configure and build take a few minutes.
  The libraries are built statically (`BUILD_SHARED_LIBS OFF`), and HTTPS works through Windows
  SChannel, so there is no need to install OpenSSL.
- **kuba--/zip** is a small C library built on top of miniz, so it needs no zlib. It is compiled
  as a static library together with the project.

JSON + HTTP example:

```cpp
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>

cpr::Response r = cpr::Get(cpr::Url{"https://httpbin.org/json"});
if (r.status_code == 200) {
    nlohmann::json j = nlohmann::json::parse(r.text);
    std::cout << j["slideshow"]["title"] << std::endl;
}
```

ZIP example (create an archive, then extract it):

```cpp
#include <zip.h>
#include <cstring>
#include <filesystem>

// Compress (compression level 0-9, mode 'w' = write, 'a' = append, 'r' = read)
struct zip_t* zip = zip_open("archive.zip", ZIP_DEFAULT_COMPRESSION_LEVEL, 'w');
zip_entry_open(zip, "hello.txt");
const char* text = "Hello from zip!";
zip_entry_write(zip, text, strlen(text));
zip_entry_close(zip);
zip_entry_open(zip, "data/config.json");
zip_entry_fwrite(zip, "config.json");   // add an existing file from disk
zip_entry_close(zip);
zip_close(zip);

// Extract the whole archive (the target directory must already exist)
std::filesystem::create_directories("output");
zip_extract("archive.zip", "output", nullptr, nullptr);
```

## How templates work

Files in `templates/` are copied into the new project, and placeholders in their content are
replaced:

- `{{PROJECT_NAME}}`, `{{CMAKE_VERSION}}`, `{{RAYLIB_VERSION}}` – project name, CMake and raylib
  versions.
- `#{{...}}` in `templates/CMakeLists.txt` (e.g. `#{{SDL_FETCH}}`, `#{{LIBRARY_TARGET}}`) –
  spots where the content of `*.template.txt` snippets is inserted. When an option is disabled,
  the placeholder is removed.
- `{{LINK_TARGET}}` / `{{LINK_SCOPE}}` in `*-link.template.txt` snippets – the link target and
  scope, depending on the project type (`${PROJECT_NAME} PRIVATE` or `${PROJECT_NAME}Lib PUBLIC`).
- `//{{INCLUDES}}`, `//{{INIT}}`, `//{{UPDATE}}`, `//{{DRAW}}`, `//{{SHUTDOWN}}` in
  `templates/RAYLIB/main.cpp` – filled from `*.snippet.txt` files (sections start with `//@@INIT`
  etc.): `RAYLIB/main-default.snippet.txt`, `I18N/main.snippet.txt`, `GAMEPAD/main.snippet.txt`.

```
templates/
├── CMakeLists.txt, main.cpp, launch.json, tasks.json, .gitignore
├── console-options.template.txt, assets-copy.template.txt
├── LIB/      # library target, .hpp/.cpp templates and main.cpp for the lib type
├── SDL/      # fetch, link, DLL copy, sample main.cpp
├── RAYLIB/   # fetch, link, main.cpp + snippet, launch/tasks (Win/Linux/Web), Web + console options
├── JSON/     # fetch, link
├── HTTP/     # fetch, link
├── ZIP/      # fetch, link
├── I18N/     # Translations library, lang/*.json, fonts/, main snippet
└── GAMEPAD/  # RayLibGamePadLib copy, main snippet
```

### Adding a new library

1. Create `templates/<NAME>/` with `<name>-fetch.template.txt` (`FetchContent_Declare` +
   `FetchContent_MakeAvailable`) and `<name>-link.template.txt`
   (`target_link_libraries({{LINK_TARGET}} {{LINK_SCOPE}} <target>)`).
2. Add the `#{{<NAME>_FETCH}}` and `#{{<NAME>_TARGET_LINK}}` placeholders to
   `templates/CMakeLists.txt`.
3. In [include/projectGenerator.hpp](include/projectGenerator.hpp) add the flag constants,
   keys in `CmakeParamsKeys`, paths in a new `<NAME>TemplateFiles` namespace and a field in
   `ProjectParams`.
4. In [src/projectGenerator.cpp](src/projectGenerator.cpp) handle the flag in
   `getParamsFromArgs`, extend `updateCmakeListsFile` and add the option to `printHelp`.
