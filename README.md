# CAD Sketcher

A 2D sketching app for Windows, written in C++17 with Qt Widgets. Draw points, lines, rectangles and circles on a grid, then edit, undo and save your sketch.

![A plate with five holes drawn in CAD Sketcher](docs/screenshot.png)

## Features

- **Draw** by pressing, dragging and releasing the left mouse button. Shapes snap to a 10-unit grid unless you turn snapping off.
- **Select and delete** a shape by clicking near its outline. The status bar shows its size.
- **Undo and redo** every drawing and deletion.
- **Zoom** with the mouse wheel around the cursor, and **pan** by dragging with the middle button.
- **Save and open** sketches as `.cadsketch` files, which are plain JSON. The app warns you before you lose unsaved work.

| Key | Action | Key | Action |
|---|---|---|---|
| S | Select | G | Snap to grid on or off |
| P | Point | Home | Reset the view |
| L | Line | Esc | Cancel or clear selection |
| R | Rectangle | Delete | Delete the selected shape |
| C | Circle | Ctrl+Z, Ctrl+Y | Undo, redo |

## Build and test

You need Visual Studio 2022 with **Desktop development with C++**, and Qt 6.9.2 for MSVC 2022. Run these in the **x64 Native Tools Command Prompt**, changing the Qt path to yours:

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.9.2/msvc2022_64
cmake --build build
set PATH=C:\Qt\6.9.2\msvc2022_64\bin;%PATH%
ctest --test-dir build --output-on-failure
build\CAD-Sketcher.exe
```

You can also open `CAD-Sketcher.sln` if you have the Qt Visual Studio Tools extension.

## How it works

| File | Purpose |
|---|---|
| `Shape` | One shape, the distance from a position to its outline, and its JSON form |
| `SketchDocument` | The list of shapes, undo commands, saving and loading |
| `SketchCanvas` | Drawing, mouse input, snapping, zoom and pan |
| `CADSketcher` | The main window, menus and toolbar |
| `tests/SketchTests.cpp` | Tests for geometry, undo, files, mouse drawing and shortcuts |

- Sketch coordinates have Y pointing up, and `SketchCanvas` converts them to screen pixels.
- Every edit is a command on a `QUndoStack`, which also tracks unsaved changes.
- A damaged file is rejected as a whole, so opening one never changes the current sketch.

## Limits

Shapes can't be moved or resized after drawing, and there are no dimensions or constraints yet.
