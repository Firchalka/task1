CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11

all: myprogram

myprogram: myprogram.c
	$(CC) $(CFLAGS) -o myprogram myprogram.c

clean:
	rm -f myprogram *.gz fileA fileB fileC fileD

.PHONY: all clean
