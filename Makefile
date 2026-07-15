CC      ?= cc
CFLAGS  ?= -O2 -std=c11 -Wall -Wextra
LDLIBS   = -lm
SRC      = src/stats.c src/render.c src/main.c
BIN      = bin/sparkbin

all: $(BIN)

$(BIN): $(SRC) src/stats.h src/render.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(SRC) -o $(BIN) $(LDLIBS)

test:
	@mkdir -p bin
	$(CC) $(CFLAGS) tests/test_sparkbin.c src/stats.c src/render.c -o bin/test_sparkbin $(LDLIBS)
	./bin/test_sparkbin

clean:
	rm -rf bin

.PHONY: all test clean
