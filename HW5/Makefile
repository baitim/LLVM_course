CC = $(shell command -v clang || echo clang-15)
CXX = $(shell command -v clang++ || echo clang++-15)
LLVM_CONFIG = $(shell command -v llvm-config || echo llvm-config-15)
BISON = bison
FLEX = flex
-include .tools/local.mk

FRAMES = 150
HEAT_OBJECTS = build/parser.o build/lexer.o build/compiler.o build/main.o
HEAT_CXXFLAGS = $(shell $(LLVM_CONFIG) --cppflags) -std=c++17 -O2 -Ifrontend -Ibuild
HEAT_LIBS = $(shell $(LLVM_CONFIG) --ldflags --libs core mcjit native --system-libs)
CHECK_BACKEND = ../HW4/test/check_backend.c

all: heatc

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

build/sim.o: ../HW1/sim.c ../HW1/sim.h | build
	$(CC) -c $< -o $@

heatc: $(HEAT_OBJECTS) build/window.o build/sim.o
	$(CXX) $^ $(HEAT_LIBS) -lSDL2 -o $@

build/lang_check_backend.o: $(CHECK_BACKEND) ../HW1/sim.h | build
	$(CC) -O2 -I../HW1 -DsimInit=displayInit -DsimFlush=displayFlush -DsimExit=displayExit -c $< -o $@

build/heatc_check: $(HEAT_OBJECTS) build/lang_check_backend.o
	$(CXX) $^ $(HEAT_LIBS) -o $@

build/app_ref: ../HW1/app.c ../HW1/start.c $(CHECK_BACKEND) ../HW1/sim.h | build
	$(CC) -O2 -I../HW1 $(filter %.c,$^) -o $@

check: check-lang

check-lang: heatc build/heatc_check build/app_ref
	./heatc --emit-ir app.heat > build/app.ll
	$(shell $(LLVM_CONFIG) --bindir)/llvm-as build/app.ll -o /dev/null
	python3 test/check_lang.py $(FRAMES)

clean:
	rm -rf build heatc

.PHONY: all check check-lang clean
