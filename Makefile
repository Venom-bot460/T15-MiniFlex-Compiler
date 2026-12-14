CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Isrc
SOURCES = src/main.c src/automata.c src/compiler.c

ifeq ($(OS),Windows_NT)
TARGET = regextool.exe
else
TARGET = regextool
endif

all: regextool

regextool: $(TARGET)

$(TARGET): $(SOURCES) src/regextool.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f regextool regextool.exe generated_scanner.c

.PHONY: all clean
