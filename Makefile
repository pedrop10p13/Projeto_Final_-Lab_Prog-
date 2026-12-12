CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic -MMD -MP
CPPFLAGS = -Iinclude
LDLIBS = -lm
LIB = libambtc.a
OBJ = src/btc.o src/pgm.o src/bitstream.o
EXE =
ifeq ($(OS),Windows_NT)
EXE = .exe
endif

.PHONY: all test
all: decoder$(EXE)

.PHONY: equipe
equipe: all encoder$(EXE) avaliador$(EXE)

encoder$(EXE): apps/encoder.o src/comprimir.o $(LIB)
	$(CC) $^ $(LDLIBS) -o $@

$(LIB): $(OBJ)
	$(AR) rcs $@ $^

decoder$(EXE) avaliador$(EXE): %$(EXE): apps/%.o $(LIB)
	$(CC) $^ $(LDLIBS) -o $@

teste$(EXE): tests/teste.o $(LIB)
	$(CC) $^ $(LDLIBS) -o $@

test: teste$(EXE)
	./teste$(EXE)

-include $(OBJ:.o=.d) src/comprimir.d apps/encoder.d apps/decoder.d apps/avaliador.d tests/teste.d
