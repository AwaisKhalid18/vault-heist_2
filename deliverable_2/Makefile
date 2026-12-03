# Vault Heist: The Escape Network — Deliverable 02
#
#   mingw32-make tests   build + run the engine test suite (no SFML needed)
#   mingw32-make game    build the playable campaign (needs SFML 3)
#   mingw32-make all     both
#   mingw32-make clean
#
# The two targets are deliberately separate: the engine (Partner 1, Awais) must build and be
# tested with no reference whatsoever to the graphical layer (Partner 2, Ali).

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Iinclude
LDFLAGS_SFML := -lsfml-graphics -lsfml-window -lsfml-system

BUILD := build

CORE_SRC  := $(wildcard src/core/*.cpp)
GAME_SRC  := $(wildcard src/game/*.cpp) src/main.cpp
TEST_SRC  := $(wildcard tests/*.cpp)

CORE_OBJ  := $(patsubst %.cpp,$(BUILD)/%.o,$(CORE_SRC))
GAME_OBJ  := $(patsubst %.cpp,$(BUILD)/%.o,$(GAME_SRC))
TEST_OBJ  := $(patsubst %.cpp,$(BUILD)/%.o,$(TEST_SRC))

.PHONY: all tests game clean run-tests

all: tests game

tests: $(BUILD)/engine_tests.exe

game: $(BUILD)/vaultheist.exe

$(BUILD)/engine_tests.exe: $(CORE_OBJ) $(TEST_OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD)/vaultheist.exe: $(CORE_OBJ) $(GAME_OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS_SFML)

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run-tests: tests
	./$(BUILD)/engine_tests.exe

clean:
	rm -rf $(BUILD)
