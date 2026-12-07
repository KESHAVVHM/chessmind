CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Icpp/include -Itests

CORE_SRCS := cpp/src/Position.cpp cpp/src/Move.cpp cpp/src/Board.cpp cpp/src/MoveGenerator.cpp cpp/src/GameState.cpp
TEST_SRCS := tests/MoveGenerationTests.cpp tests/SpecialMovesTests.cpp tests/GameStateTests.cpp

.PHONY: test clean

test: chess_tests.exe
	./chess_tests.exe

chess_tests.exe: $(CORE_SRCS) $(TEST_SRCS)
	$(CXX) $(CXXFLAGS) -o $@ $(CORE_SRCS) $(TEST_SRCS)

clean:
	rm -f chess_tests.exe
