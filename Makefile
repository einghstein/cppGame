# Any .cpp file placed in src/engine/, src/game/ or src/content/ is picked up automatically.
CXX      := g++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Wno-missing-field-initializers -MMD -MP -Isrc -I/usr/local/include
LIBS     := -lsfml-audio-s -lFLAC -lvorbisenc -lvorbisfile -lvorbis -logg -lsfml-graphics-s -lsfml-window-s -lsfml-system-s -lfreetype -lz -lbz2 -lpng16 \
            -lGL -lX11 -lXrandr -lXcursor -lXfixes -lXi -ludev \
            -l:libxkbcommon.so.0 -l:libxkbcommon-x11.so.0 -pthread

GAME_OBJECTS   := $(patsubst src/%.cpp,build/obj/%.o,$(wildcard src/game/*.cpp src/content/*.cpp))
ENGINE_OBJECTS := $(patsubst src/%.cpp,build/obj/%.o,$(wildcard src/engine/*.cpp))
OBJECTS        := build/obj/main.o $(GAME_OBJECTS) $(ENGINE_OBJECTS)

build/game: $(OBJECTS)
	$(CXX) $^ $(LIBS) -o $@

# The game logic runs without a window, so it can be tested on its own.
test: build/run-tests
	@./build/run-tests --list | xargs -P4 -n1 ./build/run-tests && echo "ALL GOOD" || (echo "SOMETHING FAILED, look for FAIL above"; false)
build/run-tests: build/obj/tests/GameTests.o $(GAME_OBJECTS)
	$(CXX) $^ -o $@

build/obj/tests/%.o: tests/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/obj/%.o: src/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

.PHONY: test
-include $(OBJECTS:.o=.d) build/obj/tests/GameTests.d
