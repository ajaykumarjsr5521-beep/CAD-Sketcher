# CAD Sketcher

The starting point for a 2D CAD sketching app in C++ and Qt Widgets.

## Status

Early work in progress, and it does not compile yet. The code so far sets up a main window with a button grid and a toolbar that has one placeholder tool. No drawing features exist.

## Requirements

- Windows and Visual Studio 2022 (toolset v143)
- Qt 6.9.2 with the Qt Visual Studio Tools extension

Open `CAD-Sketcher.sln` to work on it.

## Layout

| File | Purpose |
|---|---|
| `CAD-Sketcher/main.cpp` | Starts the application |
| `CAD-Sketcher/CADSketcher.h`, `.cpp` | Main window, buttons and toolbar |
| `CAD-Sketcher/CADSketcher.ui` | Qt Designer form |
