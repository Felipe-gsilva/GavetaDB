BUILD_TYPE ?= Debug
BUILD_DIR  := build/$(BUILD_TYPE)
CMAKE_ARGS ?= -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
SRCS       := $(shell find src test -name '*.c' | sort)

.PHONY: all configure build test clean lint lint-fix lint-makefile
.DELETE_ON_ERROR:

all: build

configure: $(BUILD_DIR)/CMakeCache.txt

$(BUILD_DIR)/CMakeCache.txt: CMakeLists.txt
	cmake -S . -B $(BUILD_DIR) \
		-DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
		$(CMAKE_ARGS)

$(BUILD_DIR)/compile_commands.json: $(BUILD_DIR)/CMakeCache.txt

build: configure
	cmake --build $(BUILD_DIR) --parallel

test: build
	ctest --test-dir $(BUILD_DIR) --output-on-failure

clean:
	rm -rf build

lint: $(BUILD_DIR)/compile_commands.json
	clang-tidy -p $(BUILD_DIR) --quiet $(SRCS)

lint-makefile:
	@command -v checkmake >/dev/null || { echo "checkmake not installed (https://github.com/checkmake/checkmake)"; exit 1; }
	checkmake Makefile

lint-fix: $(BUILD_DIR)/compile_commands.json
	clang-tidy -p $(BUILD_DIR) --quiet --fix --format-style=none \
		--checks='-misc-use-internal-linkage,-misc-unused-parameters' $(SRCS)
