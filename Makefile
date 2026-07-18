CXX ?= c++
CPPFLAGS =
CXXFLAGS = -O3 -DNDEBUG -std=c++20 -Wall -Wextra -Wpedantic
LDFLAGS =

SRC := src/rcrst.cpp
BIN := build/rcrst

.PHONY: all clean test quality-gate reproduce tables baselines

all: $(BIN)

$(BIN): $(SRC)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SRC) $(LDFLAGS) -o $(BIN)

clean:
	rm -rf build

test: $(BIN)
	RCRST_SOLVER=$(abspath $(BIN)) python3 -m unittest discover -s tests -p 'test_*.py'

quality-gate: $(BIN)
	python3 evaluation/compare_frontiers.py \
		--solver $(BIN) \
		--dataset benchmarks/quality_instances.jsonl \
		--mode quality

reproduce: $(BIN)
	python3 evaluation/export_results.py all --solver $(BIN)
	python3 evaluation/run_ablation.py --solver-source $(SRC)
	python3 evaluation/render_tables.py

tables:
	python3 evaluation/render_tables.py

baselines:
	$(MAKE) -C baselines
