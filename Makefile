CXX       := g++
CXXFLAGS  := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Icore/include -Ifrontend/include
LIBFLAGS  := -fPIC -fvisibility=hidden -fvisibility-inlines-hidden -DCOLECO_CORE_BUILD_SHARED=1
RPATH     := -Wl,-rpath,'$$ORIGIN'
GUI_LIBS  := -ldl -lz -pthread

CORE_LIB     := libciphercolecovision_core.so
CORE_SONAME  := libciphercolecovision_core.so.1

CORE_SRCS := core/src/platform.cpp \
             core/src/z80.cpp \
             core/src/tms9918a.cpp \
             core/src/sn76489.cpp \
             core/src/ay8910.cpp \
             core/src/controller.cpp \
             core/src/memory.cpp \
             core/src/colecovision.cpp \
             core/src/config.cpp

CORE_OBJS := $(CORE_SRCS:.cpp=.o)
GUI_OBJ   := frontend/src/sdl2_gui.o
MAIN_OBJ  := frontend/src/main.o
TEST_OBJ  := tests/test_suite.o

.PHONY: all core headless tests clean install-deps

all: core CipherColecoVision

core: $(CORE_LIB)

$(CORE_LIB): $(CORE_OBJS)
	$(CXX) -shared -Wl,-soname,$(CORE_SONAME) -o $@ $^
	ln -sf $(CORE_LIB) $(CORE_SONAME)

core/src/%.o: core/src/%.cpp
	$(CXX) $(CXXFLAGS) $(LIBFLAGS) -c $< -o $@

CipherColecoVision: $(CORE_LIB) $(GUI_OBJ) $(MAIN_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(GUI_OBJ) $(MAIN_OBJ) -L. -lciphercolecovision_core $(RPATH) $(GUI_LIBS)

$(GUI_OBJ): frontend/src/sdl2_gui.cpp frontend/include/sdl2_gui.h frontend/include/bitmap_font.h \
            frontend/include/desktop_style.hpp frontend/include/desktop_ui.hpp \
            frontend/include/sdl2_minimal.h frontend/include/host_features.hpp \
            frontend/include/ac_coupling.hpp frontend/include/frame_pacer.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(MAIN_OBJ): frontend/src/main.cpp frontend/include/sdl2_gui.h core/include/colecovision.h core/include/config.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

headless: $(CORE_LIB) frontend/src/main.cpp
	$(CXX) $(CXXFLAGS) -DCOLECO_HEADLESS_ONLY=1 -o CipherColecoVision_headless frontend/src/main.cpp -L. -lciphercolecovision_core $(RPATH)

tests: $(CORE_LIB) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) -o CipherColecoVision_tests $(TEST_OBJ) -L. -lciphercolecovision_core $(RPATH)
	./CipherColecoVision_tests

$(TEST_OBJ): tests/test_suite.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(CORE_OBJS) $(GUI_OBJ) $(MAIN_OBJ) $(TEST_OBJ) \
	      $(CORE_LIB) $(CORE_SONAME) \
	      CipherColecoVision CipherColecoVision_headless CipherColecoVision_tests

install-deps:
	sudo apt-get update && sudo apt-get install -y build-essential cmake zlib1g-dev libsdl2-2.0-0 zenity
