# Vault Heist: The Escape Network - Deliverable 02
#
#   mingw32-make run-tests          build and run the engine suite   (no SFML needed)
#   mingw32-make run-mission-tests  build and run the ten missions   (no SFML needed)
#   mingw32-make run-all-tests      both suites
#   mingw32-make evidence           regenerate the three docs/ reports
#   mingw32-make game               build the playable campaign      (needs SFML 3)
#   mingw32-make all                tests and game
#   mingw32-make clean
#
# The two targets are deliberately separate. The engine (Partner 1, Awais) must build and
# be tested with no reference whatsoever to the graphical layer (Partner 2, Ali), and
# 'tests' is what proves it: if an algorithm ever picked up a dependency on the interface,
# that target would stop linking.

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Iinclude

BUILD := build

# Where SFML 3 lives. Override on the command line if your install differs:
#   mingw32-make game SFML_DIR=/your/path
SFML_DIR ?= C:/msys64/ucrt64

# Static by default, so the finished game is one self-contained .exe with no DLLs to chase
# and no chance of picking up a mismatched runtime from somewhere else on PATH.
GAME_CXXFLAGS := $(CXXFLAGS) -DSFML_STATIC -I$(SFML_DIR)/include
GAME_LDFLAGS  := -L$(SFML_DIR)/lib \
                 -lsfml-graphics-s -lsfml-window-s -lsfml-audio-s -lsfml-system-s \
                 -lvorbisenc -lvorbisfile -lvorbis -lFLAC -logg -lssp \
                 -lopengl32 -lglu32 -lfreetype -lbz2 -lpng16 -lz -lharfbuzz -lusp10 \
                 -lgdi32 -lrpcrt4 -luser32 -ldwrite -lglib-2.0 -lintl -lws2_32 -lole32 \
                 -lwinmm -lshlwapi -luuid -latomic -lm -lpcre2-8 -lgraphite2 \
                 -lbrotlidec -lbrotlicommon \
                 -static -static-libgcc -static-libstdc++

CORE_SRC := $(wildcard src/core/*.cpp)
GAME_SRC := $(wildcard src/game/*.cpp) src/main.cpp
TEST_SRC := $(wildcard tests/*.cpp)

.PHONY: all tests game mission-tests run-tests run-mission-tests run-all-tests evidence clean

all: tests game

tests: $(BUILD)/engine_tests.exe $(BUILD)/mission_tests.exe

game: $(BUILD)/vaultheist.exe

$(BUILD)/engine_tests.exe: $(CORE_SRC) $(TEST_SRC)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -Itests -o $@ $(CORE_SRC) $(TEST_SRC)

# The mission rules, played without a window. MissionSession has no SFML reference, so this
# links the engine, the level data, the scoring and the rules - and nothing else.
MISSION_SRC := src/game/LevelManager.cpp src/game/ScoreManager.cpp src/game/MissionSession.cpp

mission-tests: $(BUILD)/mission_tests.exe

$(BUILD)/mission_tests.exe: $(CORE_SRC) $(MISSION_SRC) tests/game/MissionTests.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -Itests -o $@ $(CORE_SRC) $(MISSION_SRC) tests/game/MissionTests.cpp

$(BUILD)/vaultheist.exe: $(CORE_SRC) $(GAME_SRC)
	@mkdir -p $(BUILD)
	$(CXX) $(GAME_CXXFLAGS) -o $@ $(CORE_SRC) $(GAME_SRC) $(GAME_LDFLAGS)

run-tests: $(BUILD)/engine_tests.exe
	./$(BUILD)/engine_tests.exe

run-mission-tests: $(BUILD)/mission_tests.exe
	./$(BUILD)/mission_tests.exe

# Both suites, one after the other.
run-all-tests: run-tests run-mission-tests

evidence: tests
	./$(BUILD)/engine_tests.exe > docs/TEST_REPORT.txt
	./$(BUILD)/engine_tests.exe --evidence > docs/EXECUTION_EVIDENCE.txt
	./$(BUILD)/mission_tests.exe > docs/MISSION_REPORT.txt

clean:
	rm -rf $(BUILD)
