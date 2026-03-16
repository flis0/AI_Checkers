# AI Checkers (C++ & ImGui)

A simple Player vs. AI Checkers game written in C++17 for the "Algorithm design and analysis" course on WUST (PWr). Instead of a traditional game engine, the graphics, board, and menus are rendered entirely using Dear ImGui's custom drawing API (OpenGL3 backend). 

## Features
* **AI Opponent:** Plays against the user using the Minimax algorithm with simple but clever board evaluation.
* **Custom Ruleset:**
  * Captures are not mandatory.
  * Only one capture is allowed per turn.
  * Back captures are allowed for all pawns.
  * Queens "fly" but must stop at the first empty tile after a capture.
* **Minimalist UI:** Clean interface drawn with `ImDrawList`.

## How to Build

The project uses CMake (minimum version 3.14). The build script automatically fetches GLFW from GitHub, but it expects the Dear ImGui source files to be present in the project directory.

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

*Note: The project loads the Roboto font from `../../fonts/Roboto-Bold.ttf`. Make sure your working directory is set correctly when running the executable so it can find the font file.*

## Dependencies & Credits

This project relies on the following open-source work:

* **[Dear ImGui](https://github.com/ocornut/imgui)**
  * **Purpose:** Core UI and custom 2D rendering.
  * **License:** [MIT License](https://github.com/ocornut/imgui/blob/master/LICENSE.txt)

* **[GLFW](https://github.com/glfw/glfw)**
  * **Purpose:** Window creation and OpenGL context management.
  * **License:** [zlib/libpng license](https://www.glfw.org/license.html)

* **[Roboto Font](https://fonts.google.com/specimen/Roboto)**
  * **Purpose:** Primary application typeface.
  * **License:** [SIL Open Font License, Version 1.1](https://scripts.sil.org/OFL)