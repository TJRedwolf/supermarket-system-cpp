CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -MMD -MP -Iinclude

# 跨平台环境检测：区分 Linux/macOS、Windows(MSYS2/Git Bash) 与 Windows(CMD/PowerShell)
ifeq ($(OS),Windows_NT)
	EXE := .exe
	ifneq ($(MSYSTEM),)
		IS_WIN_CMD := 0
	else ifneq ($(findstring sh,$(notdir $(SHELL))),)
		IS_WIN_CMD := 0
	else
		IS_WIN_CMD := 1
	endif
else
	EXE :=
	IS_WIN_CMD := 0
endif

TARGET   := build/supermarket$(EXE)
ASAN_BIN := build/supermarket_asan$(EXE)
SRCS     := $(wildcard src/*.cpp)
OBJS     := $(patsubst src/%.cpp,build/%.o,$(SRCS))
DEPS     := $(OBJS:.o=.d)

ifeq ($(IS_WIN_CMD),1)
	MKDIR_BUILD := if not exist build mkdir build
	RM_BUILD    := if exist build rmdir /s /q build
	RUN_CMD     := $(subst /,\,$(TARGET))
else
	MKDIR_BUILD := mkdir -p build
	RM_BUILD    := rm -rf build
	RUN_CMD     := ./$(TARGET)
endif

.PHONY: all run asan test clean

all: $(TARGET)

$(TARGET): $(OBJS)
	@$(MKDIR_BUILD)
	$(CXX) $(CXXFLAGS) $^ -o $@

build/%.o: src/%.cpp
	@$(MKDIR_BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

asan: $(SRCS)
	@$(MKDIR_BUILD)
	$(CXX) -std=c++17 -Wall -Wextra -fsanitize=address,undefined -g -Iinclude $^ -o $(ASAN_BIN)

test: $(TARGET)
ifeq ($(IS_WIN_CMD),1)
	@if exist build\_smoke rmdir /s /q build\_smoke
	@mkdir build\_smoke
	@copy /y inventory.txt build\_smoke\ >nul
	@copy /y users.txt build\_smoke\ >nul
	@copy /y cart.txt build\_smoke\ >nul
	@cmd /c "cd /d build\_smoke && (echo 4& echo y) | ..\supermarket.exe >nul"
	@rmdir /s /q build\_smoke
	@echo Smoke test passed.
else
	@rm -rf /tmp/supermarket_smoke && mkdir -p /tmp/supermarket_smoke && \
	cp inventory.txt users.txt cart.txt /tmp/supermarket_smoke/ && \
	(cd /tmp/supermarket_smoke && printf "4\ny\n" | $(abspath $(TARGET)) > /dev/null) && \
	rm -rf /tmp/supermarket_smoke && echo "Smoke test passed."
endif

run: $(TARGET)
	$(RUN_CMD)

clean:
	$(RM_BUILD)

-include $(DEPS)
