CC      := gcc
CFLAGS  := -Wall -Wextra -Werror -std=c11 -Iinclude
LDFLAGS :=

TARGET  := serial_lab
SRC     := src/main.c
OBJ     := $(SRC:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) $(OBJ)
