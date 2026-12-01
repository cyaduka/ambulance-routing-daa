# Build:  make            (Windows with MinGW-w64: mingw32-make)
# From Linux you can cross-compile:  make CXX=x86_64-w64-mingw32-g++-posix
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
CORE = src/core/graph.cpp src/core/core.cpp src/core/dp.cpp src/core/dispatch.cpp \
       src/core/allocation.cpp src/core/benchmark.cpp
GUI  = src/gui/main_win.cpp src/gui/draw.cpp src/gui/app.cpp src/gui/citymap.cpp
HEADERS = $(wildcard src/core/*.h src/gui/*.h)

AmbulanceGUI.exe: $(CORE) $(GUI) $(HEADERS)
	$(CXX) $(CXXFLAGS) -Isrc/core -Isrc/gui -o $@ $(GUI) $(CORE) -mwindows -lgdiplus -lgdi32 -lcomdlg32 -static

# Regenerates the screenshots in screenshots/ (runs the program in --shot mode).
SHOTS = dispatch_search dispatch_drive dispatch_arrived capacity_shock random_city allocation race how bad_file
screenshots: AmbulanceGUI.exe
	for s in $(SHOTS); do ./AmbulanceGUI.exe --shot $$s screenshots/$$s.png 1920 1080; done

clean:
	rm -f AmbulanceGUI.exe

.PHONY: screenshots clean
