CC      = gcc
CFLAGS  = -Wall -Wextra
TARGET  = rush
SRC     = rush.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)
