CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic -MMD -MP
CPPFLAGS = -Iinclude
LDLIBS = -lm
LIB = libambtc.a
OBJ = src/btc.o src/pgm.o src/bitstream.o src/comprimir.o
EXE =
ifeq ($(OS),Windows_NT)
EXE = .exe
endif

.PHONY: all test equipe
equipe: all
all: encoder$(EXE) decoder$(EXE) avaliador$(EXE)

$(LIB): $(OBJ)
	$(AR) rcs $@ $^

encoder$(EXE) decoder$(EXE) avaliador$(EXE): %$(EXE): apps/%.o $(LIB)
	$(CC) $^ $(LDLIBS) -o $@

teste$(EXE): tests/teste.o $(LIB)
	$(CC) $^ $(LDLIBS) -o $@

test: all teste$(EXE)
	./teste$(EXE)

-include $(OBJ:.o=.d) apps/encoder.d apps/decoder.d apps/avaliador.d tests/teste.d
