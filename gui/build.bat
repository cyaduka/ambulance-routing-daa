@echo off
rem Builds AmbulanceGUI.exe with MinGW-w64 g++ (MSYS2, w64devkit or Code::Blocks MinGW).
rem Needs nothing else: GDI+ and the Win32 API come with Windows.
g++ -std=c++17 -O2 -Isrc/core -Isrc/gui -o AmbulanceGUI.exe ^
  src/gui/main_win.cpp src/gui/draw.cpp src/gui/app.cpp src/gui/citymap.cpp ^
  src/core/graph.cpp src/core/core.cpp src/core/dp.cpp src/core/dispatch.cpp ^
  src/core/allocation.cpp src/core/benchmark.cpp ^
  -mwindows -lgdiplus -lgdi32 -lcomdlg32 -static
if errorlevel 1 (
  echo Build failed.
  exit /b 1
)
echo Built AmbulanceGUI.exe  -  double-click it, or run: AmbulanceGUI.exe
