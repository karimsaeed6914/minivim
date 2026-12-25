CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g
OBJ = main.o editor.o buffer.o history.o

all: minivim

minivim: $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@

%.o: %.c buffer.h editor.h history.h vim_io.h
	$(CC) $(CFLAGS) -c $< -o $@

test: minivim
	sh tests/run.sh

clean:
	rm -f $(OBJ) minivim
