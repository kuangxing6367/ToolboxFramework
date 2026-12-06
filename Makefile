# wbui Toolbox Framework - MinGW-w64 build
#   make          -> 64-bit build  (bin/Toolbox-x64.exe)
#   make 32       -> 32-bit build  (bin/Toolbox-x86.exe, runs on Windows XP)
#   make clean    -> remove build artifacts

CXX64  ?= g++
RC64   ?= windres
CXX32  ?= i686-w64-mingw32-g++
RC32   ?= i686-w64-mingw32-windres

# Target Windows XP (5.1) explicitly so no Vista+ API can leak in.
XPDEFS   := -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -D_WIN32_IE=0x0600
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra $(XPDEFS) -Iinclude -Isrc/app
LDFLAGS  := -mwindows -static -static-libgcc -static-libstdc++
LIBS     := -luser32 -lgdi32 -lkernel32 -lshell32 -lshlwapi -lcomdlg32 -lole32

SOURCES := \
	src/framework/core.cpp \
	src/framework/controls.cpp \
	src/framework/iconcache.cpp \
	src/app/model.cpp \
	src/app/mainwindow.cpp \
	src/app/main.cpp

OBJ64 := $(patsubst %.cpp,build64/%.o,$(SOURCES))
OBJ32 := $(patsubst %.cpp,build32/%.o,$(SOURCES))

.PHONY: all 32 test clean

all: bin/Toolbox-x64.exe

32: bin/Toolbox-x86.exe

test: bin/scanner-test.exe

bin/scanner-test.exe: tests/scanner_test.cpp src/framework/core.cpp src/app/model.cpp
	@mkdir -p bin
	$(CXX64) $(CXXFLAGS) $^ -o $@ -static -static-libgcc -static-libstdc++ $(LIBS)

bin/Toolbox-x64.exe: $(OBJ64) build64/resource.o
	@mkdir -p bin
	$(CXX64) $(CXXFLAGS) $(OBJ64) build64/resource.o -o $@ $(LDFLAGS) $(LIBS)

bin/Toolbox-x86.exe: $(OBJ32) build32/resource.o
	@mkdir -p bin
	$(CXX32) $(CXXFLAGS) $(OBJ32) build32/resource.o -o $@ $(LDFLAGS) $(LIBS)

build64/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX64) $(CXXFLAGS) -c $< -o $@

build32/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX32) $(CXXFLAGS) -c $< -o $@

build64/resource.o: res/app.rc res/app.ico res/manifest.xml res/resource.h
	@mkdir -p build64
	$(RC64) -I res -i res/app.rc -o $@

build32/resource.o: res/app.rc res/app.ico res/manifest.xml res/resource.h
	@mkdir -p build32
	$(RC32) -I res -i res/app.rc -o $@

clean:
	rm -rf build64 build32
	rm -f bin/Toolbox-x64.exe bin/Toolbox-x86.exe
