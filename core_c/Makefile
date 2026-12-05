CC = gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
LDLIBS ?= -lm
SOURCES = main.c jogo.c busca.c hash.c ordenacao.c

ifeq ($(OS),Windows_NT)
EXE = .exe
PYTHON = python
TEST_RUN = .\test_core.exe
else
EXE =
PYTHON = python3
TEST_RUN = ./test_core
endif

played$(EXE): $(SOURCES) jogo.h busca.h hash.h ordenacao.h
	$(CC) $(CFLAGS) -o $@ $(SOURCES) $(LDLIBS)

clean:
	rm -f played played.exe test_core test_core.exe

test_core$(EXE): test_core.c jogo.c busca.c hash.c ordenacao.c jogo.h busca.h hash.h ordenacao.h
	$(CC) $(CFLAGS) -o $@ test_core.c jogo.c busca.c hash.c ordenacao.c $(LDLIBS)

test: test_core$(EXE) played$(EXE)
	$(TEST_RUN)
	$(PYTHON) test_cli.py ./played$(EXE)
.PHONY: clean test
