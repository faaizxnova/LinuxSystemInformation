CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -O2
CPPFLAGS = -Iinclude

TARGET = build/linux-system-info
SOURCES = $(wildcard src/*.c)
OBJECTS = $(patsubst src/%.c,build/%.o,$(SOURCES))
DEPFILES = $(OBJECTS:.o=.d)
DEPFLAGS = -MMD -MP

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $@

build/%.o: src/%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

build:
	mkdir -p build

clean:
	rm -f $(OBJECTS) $(DEPFILES) $(TARGET)

# Error : Track header dependencies so header edits cannot leave stale objects.
-include $(DEPFILES)
