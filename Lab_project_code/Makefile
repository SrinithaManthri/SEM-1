# Build the Chatty interpreter:  make     Run all tests:  make test
CC     = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2
SRC    = main.c lexer.c parser.c interp.c ast.c value.c common.c

chatty: $(SRC) $(wildcard *.h)
	$(CC) $(CFLAGS) -o chatty $(SRC) -lm

test: chatty
	sh run_tests.sh

clean:
	rm -f chatty
