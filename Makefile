# Calculadora de Conjuntos - build
# Uso: make | make test | make run | make clean
# Windows sem make: use build.ps1

CC      ?= gcc
CFLAGS  ?= -std=gnu11 -Wall -Wextra -O2
LDFLAGS ?=
LIBS    := -lm

SRC_LIB := src/common.c src/utf8.c src/platform.c src/logger.c src/greek.c \
           src/set.c src/venn.c src/import.c src/expr.c src/relation.c \
           src/report.c src/export.c src/input.c src/menus.c
OBJ_LIB := $(SRC_LIB:.c=.o)

ifeq ($(OS),Windows_NT)
  EXE := .exe
else
  EXE :=
endif

BIN  := calculadora$(EXE)
TEST := tests/run_tests$(EXE)

all: $(BIN)

$(BIN): $(OBJ_LIB) src/main.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)

$(TEST): $(OBJ_LIB) tests/test_main.c
	$(CC) $(CFLAGS) -Isrc $(LDFLAGS) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

test: $(TEST)
	./$(TEST)

run: $(BIN)
	./$(BIN)

clean:
	rm -f src/*.o $(BIN) $(TEST)

.PHONY: all test run clean
