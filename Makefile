# Builds the temporary enemy test.
# Targets: make (build everything incl. the training data generator), make train-data (write build/train_data.bin), make train (full C++ training of the network, writes assets/test_enemy/policy.bin when it passes the selection), make run, make demo, make test (headless checks), make check (enemy must not use enemy_temp), make tune (search the engine parameters in the simulator), make clean.

CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
HEADERS := $(shell find source -name '*.h')

all: build/test_enemy build/smoke_test build/train_data build/train_policy build/tune_ai

build/test_enemy: source/enemy_temp/main.cpp $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@ -lX11

build/smoke_test: source/enemy_temp/SmokeTest.cpp $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

build/train_data: source/game/enemy/train/TrainData.cpp $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

build/train_policy: source/game/enemy/train/TrainPolicy.cpp $(HEADERS)
	mkdir -p build
	$(CXX) -std=c++17 -O3 -Wall -Wextra $< -o $@

build/tune_ai: source/game/enemy/train/TuneAi.cpp $(HEADERS)
	mkdir -p build
	$(CXX) -std=c++17 -O3 -Wall -Wextra $< -o $@

run: build/test_enemy
	./build/test_enemy

demo: build/test_enemy
	./build/test_enemy --demo --debug

test: check build/smoke_test
	cd build && ./smoke_test

check:
	@if grep -rn "enemy_temp" source/game/enemy; then echo "FAIL: the enemy must not reference enemy_temp"; exit 1; else echo "ok: source/game/enemy does not reference enemy_temp"; fi

tune: build/tune_ai
	./build/tune_ai

train-data: build/train_data
	./build/train_data --out build/train_data.bin

train: build/train_policy
	./build/train_policy

clean:
	rm -rf build

.PHONY: all run demo test check train train-data tune clean
