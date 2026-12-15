CXXFLAGS ?= -O2 -Wall -Wextra
chess: Source.cpp chess.hpp
	$(CXX) $(CXXFLAGS) -std=c++17 Source.cpp -o chess

.PHONY: play test
play: chess
	./chess

test: chess
	sh tests.sh
	python3 mouse_test.py
