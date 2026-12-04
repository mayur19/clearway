BUILD ?= build
JOBS  ?= 4

.PHONY: all build test bars bench web serve clean

all: build

build:
	cmake -S . -B $(BUILD) -DCMAKE_BUILD_TYPE=Release >/dev/null
	cmake --build $(BUILD) -j $(JOBS)

test: build
	./$(BUILD)/clearway_tests

# Every bar in one table. --quick skips the slower reference self-check.
bars: build
	./$(BUILD)/cwbars

bench: build
	./$(BUILD)/cwbench --profile full

web:
	cd web && npx tsc -p .

serve: build web
	./$(BUILD)/clearwayd --port 8137 --web web

clean:
	rm -rf $(BUILD) web/dist
