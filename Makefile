CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -MMD -MP -Iinclude
TARGET   := build/supermarket
ASAN_BIN := build/supermarket_asan
SRCS     := $(wildcard src/*.cpp)
OBJS     := $(patsubst src/%.cpp,build/%.o,$(SRCS))
DEPS     := $(OBJS:.o=.d)

.PHONY: all run asan test clean

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $^ -o $@

build/%.o: src/%.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

asan: $(SRCS)
	@mkdir -p build
	$(CXX) -std=c++17 -Wall -Wextra -fsanitize=address,undefined -g -Iinclude $^ -o $(ASAN_BIN)

test: $(TARGET)
	@rm -rf /tmp/supermarket_smoke && mkdir -p /tmp/supermarket_smoke && \
	cp inventory.txt users.txt cart.txt /tmp/supermarket_smoke/ && \
	(cd /tmp/supermarket_smoke && printf "4\ny\n" | $(abspath $(TARGET)) > /dev/null) && \
	rm -rf /tmp/supermarket_smoke && echo "Smoke test passed."

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build

-include $(DEPS)
