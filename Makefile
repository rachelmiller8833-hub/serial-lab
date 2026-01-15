CC      := gcc
CFLAGS  := -Wall -Wextra -Werror -std=c11 -Iinclude
LDFLAGS :=

TARGET  := serial_lab
SRC     := src/main.c src/usage.c src/cli_parse.c src/commands.c
OBJ     := $(SRC:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) $(OBJ)
