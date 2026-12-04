ifeq ($(OS),Windows_NT)
PYTHON ?= python
else
PYTHON ?= python3
endif

.PHONY: all test gui benchmark
all:
	$(PYTHON) tools/build.py

test:
	$(PYTHON) tools/build.py --test

gui: all
	$(PYTHON) app/gui.py

benchmark: all
	$(PYTHON) tests/benchmark.py
