BUILD = build
MAP ?= /tmp/delaymsg.mm
STORE ?= $(BUILD)/delaymsg.db
GTEST_PREFIX ?= $(shell brew --prefix googletest 2>/dev/null)
CMAKE_FLAGS = $(if $(GTEST_PREFIX),-DCMAKE_PREFIX_PATH=$(GTEST_PREFIX))
LLVM ?= $(shell brew --prefix llvm 2>/dev/null)/bin/
CLANG_FORMAT ?= $(if $(wildcard $(LLVM)clang-format),$(LLVM)clang-format,clang-format)
CLANG_TIDY ?= $(if $(wildcard $(LLVM)clang-tidy),$(LLVM)clang-tidy,clang-tidy)
SDK = $(shell xcrun --show-sdk-path 2>/dev/null)
TIDY_FLAGS = $(if $(SDK),--extra-arg=-isysroot --extra-arg=$(SDK))
SOURCES = $(shell find cmd internal pkg tests -name '*.cpp' -o -name '*.h')

all: $(BUILD)/Makefile
	cmake --build $(BUILD) -j

$(BUILD)/Makefile: CMakeLists.txt
	cmake -S . -B $(BUILD) $(CMAKE_FLAGS)
	ln -sf $(BUILD)/compile_commands.json compile_commands.json

test: all
	$(BUILD)/tests

# test-race: the tests under ThreadSanitizer, then Address+UB sanitizers.
test-race:
	cmake -S . -B build-tsan -DCMAKE_BUILD_TYPE=Debug $(CMAKE_FLAGS) \
	  -DCMAKE_CXX_FLAGS="-fsanitize=thread -g" -DCMAKE_EXE_LINKER_FLAGS=-fsanitize=thread
	cmake --build build-tsan -j --target tests
	build-tsan/tests
	cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug $(CMAKE_FLAGS) \
	  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" \
	  -DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined
	cmake --build build-asan -j --target tests
	build-asan/tests

server: all
	$(BUILD)/server -p $(MAP) -s $(STORE)

client: all
	$(BUILD)/client -p $(MAP)

bench: all
	sh example/bench.sh $(BUILD)

demo: all
	sh example/demo.sh $(BUILD)

# format puts blank lines between blocks inside bodies (tools/spacing.py), then
# rewrites every source by .clang-format; format-check fails on any diff.
format:
	@python3 tools/spacing.py $(SOURCES)
	@$(CLANG_FORMAT) -i $(SOURCES)

format-check:
	@python3 tools/spacing.py --check $(SOURCES)
	@$(CLANG_FORMAT) --dry-run --Werror $(SOURCES)

# lint runs clang-tidy with the checks from .clang-tidy.
lint: all
	$(CLANG_TIDY) -p $(BUILD) --quiet $(TIDY_FLAGS) $(shell find cmd internal pkg -name '*.cpp')

# strace: the logs are build/trace_server.log and build/trace_client.log.
strace: all
	sh example/strace.sh $(BUILD)

# strace is Linux-only; on macOS this runs the strace target in a container.
# The image is built once and shared by all the labs.
STRACE_IMAGE = oslabs-strace
STRACE_PACKAGES = build-essential cmake strace procps python3 libnats-dev nats-server libsqlite3-dev

strace-docker:
	printf 'FROM ubuntu:24.04\nRUN apt-get update && apt-get install -y --no-install-recommends %s\n' \
	  "$(STRACE_PACKAGES)" | docker build -q -t $(STRACE_IMAGE) -
	docker run --rm -v "$(CURDIR)":/src:ro $(STRACE_IMAGE) sh -c '\
	  mkdir /work && cd /src && tar cf - --exclude="./build*" --exclude=./.git . | tar xf - -C /work && \
	  cd /work && cmake -S . -B build && cmake --build build -j 4 --target server client && \
	  sh example/strace.sh build'

clean:
	rm -rf $(BUILD) build-tsan build-asan compile_commands.json

.PHONY: all test test-race server client bench demo format format-check lint strace strace-docker clean
