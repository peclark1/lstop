# Makefile for lstop
CC=cc
CFLAGS=-O
TARGET=lstop

all: $(TARGET)

$(TARGET): lstop.c
	$(CC) $(CFLAGS) -o $(TARGET) lstop.c

clean:
	rm -f $(TARGET) *.o

