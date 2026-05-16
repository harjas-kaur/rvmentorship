CC=gcc
CFLAGS=-Wall -Wextra -pedantic

TARGET=uart_comm
SRC=uart_comm.c

all:
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)