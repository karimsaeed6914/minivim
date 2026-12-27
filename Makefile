CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g -I.
OBJ = src/main.o src/editor.o src/buffer.o src/history.o src/bonus.o

all: minivim

minivim: $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@

src/%.o: src/%.c src/buffer.h src/editor.h src/history.h src/bonus.h vim_io.h
	$(CC) $(CFLAGS) -c $< -o $@

test: minivim
	sh tests/run.sh

clean:
	rm -f $(OBJ) minivim
