# For another LLVM version: make CC=clang-15 CXX=clang++-15 LLVM_CONFIG=llvm-config-15
CC = $(shell command -v clang || echo clang-15)
CXX = $(shell command -v clang++ || echo clang++-15)
LLVM_CONFIG = $(shell command -v llvm-config || echo llvm-config-15)
LLVM_FLAGS = $(shell $(LLVM_CONFIG) --cppflags --ldflags --libs)
BISON = bison
FLEX = flex
-include .tools/local.mk

# number of frames in tests
FRAMES = 150

all: asm2ir heatc

sim.o: ../HW1/sim.c ../HW1/sim.h
	$(CC) -c $< -o $@

asm2ir: asm2ir.cpp sim.o
	$(CXX) $^ $(LLVM_FLAGS) -lSDL2 -o $@

# Run with a window:
#   ./asm2ir sim app.s | ./asm2ir ext app.s | ./asm2ir full app.s

# Generated IR of the modes ext and full
app_ext.ll app_full.ll: app_%.ll: asm2ir_check app.s
	FRAMES=1 ./asm2ir_check $* app.s $@ > /dev/null

#--- Tests: instead of the window the backend counts a hash of all pixels ---
check_backend.o: test/check_backend.c ../HW1/sim.h
	$(CC) -O2 -I../HW1 -c $< -o $@

asm2ir_check: asm2ir.cpp check_backend.o
	$(CXX) $^ $(LLVM_FLAGS) -o $@

# the same app in C (HW1)
app_ref: ../HW1/app.c ../HW1/start.c check_backend.o
	$(CC) -O2 -I../HW1 $^ -o $@

check: check-lang check-asm

# hashes of the C app and of all three modes must be equal
check-asm: app_ref asm2ir_check app.s
	@ref=$$(FRAMES=$(FRAMES) ./app_ref); echo "C app (HW1): $$ref"; \
	for m in sim ext full; do \
	  out=$$(FRAMES=$(FRAMES) ./asm2ir_check $$m app.s 2>/dev/null); \
	  echo "$$m: $$out"; \
	  [ "$$out" = "$$ref" ] || { echo "MISMATCH"; exit 1; }; \
	done; echo "all equal"

# Frontend (Flex + Bison C++), linked with SDL or the HW4 pixel hash backend.
HEAT_OBJECTS = build/parser.o build/lexer.o build/compiler.o build/main.o
HEAT_CXXFLAGS = $(shell $(LLVM_CONFIG) --cppflags) -std=c++17 -O2 -Ifrontend -Ibuild
HEAT_LIBS = $(shell $(LLVM_CONFIG) --ldflags --libs core mcjit native --system-libs)

build:
	mkdir -p $@

build/parser.cpp build/parser.hpp &: frontend/parser.y | build
	$(BISON) -Wall -Werror --defines=build/parser.hpp -o build/parser.cpp $<

build/lexer.cpp: frontend/lexer.l build/parser.hpp
	$(FLEX) -o $@ $<

build/%.o: build/%.cpp build/parser.hpp frontend/compiler.hpp
	$(CXX) $(HEAT_CXXFLAGS) -c $< -o $@

build/%.o: frontend/%.cpp frontend/compiler.hpp | build
	$(CXX) $(HEAT_CXXFLAGS) -c $< -o $@

build/main.o: build/parser.hpp ../HW1/sim.h

build/window.o: frontend/window.c ../HW1/sim.h | build
	$(CC) -c $< -o $@

heatc: $(HEAT_OBJECTS) build/window.o sim.o
	$(CXX) $^ $(HEAT_LIBS) -lSDL2 -o $@

# The hash backend supplies the same three display operations as window.c.
build/lang_check_backend.o: test/check_backend.c ../HW1/sim.h | build
	$(CC) -O2 -I../HW1 -DsimInit=displayInit -DsimFlush=displayFlush -DsimExit=displayExit -c $< -o $@

build/heatc_check: $(HEAT_OBJECTS) build/lang_check_backend.o
	$(CXX) $^ $(HEAT_LIBS) -o $@

check-lang: heatc build/heatc_check app_ref
	./heatc --emit-ir app.heat > build/app.ll
	$(shell $(LLVM_CONFIG) --bindir)/llvm-as build/app.ll -o /dev/null
	python3 test/check_lang.py $(FRAMES)

clean:
	rm -f sim.o check_backend.o asm2ir asm2ir_check app_ref app_ext.ll app_full.ll
	rm -rf build heatc

.PHONY: all check check-asm check-lang clean
