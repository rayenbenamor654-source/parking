CC = gcc
CFLAGS = -Wall -Wextra -std=c11 $(shell pkg-config --cflags gtk+-3.0)
SRC = $(filter-out main.c,$(wildcard *.c)) main.c
OBJ = $(SRC:.c=.o)
LIBS = $(shell pkg-config --libs gtk+-3.0) -lm

parking: $(OBJ)
	$(CC) $(OBJ) -o parking $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o parking
