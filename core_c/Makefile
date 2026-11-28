CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
LDLIBS ?= -lm
SOURCES = main.c jogo.c busca.c hash.c ordenacao.c

played: $(SOURCES) jogo.h busca.h hash.h ordenacao.h line_reader.h
	$(CC) $(CFLAGS) -o $@ $(SOURCES) $(LDLIBS)

clean:
	rm -f played test_core

test_core: test_core.c jogo.c busca.c hash.c ordenacao.c jogo.h busca.h hash.h ordenacao.h
	$(CC) $(CFLAGS) -o $@ test_core.c jogo.c busca.c hash.c ordenacao.c $(LDLIBS)

test: test_core played
	./test_core
	python3 test_cli.py ./played
.PHONY: clean test
