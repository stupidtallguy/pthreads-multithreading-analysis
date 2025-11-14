.PHONY: all clean rebuild

CC := gcc
CFLAGS := -Wall -Wextra -pthread -O2 -ggdb

TARGET = producer_consumer
SRC = producer_consumer.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

run: $(TARGET)
	./$(TARGET)

clean:
	$(RM) $(TARGET)

rebuild: clean all


# To build stuff separately
# eg: make v6_final
%: %.c makefile
	$(CC) $(CFLAGS) $*.c -o $* $(LD_FLAGS)

%.tsan: %.c makefile
	$(CC) -ggdb -Og -std=gnu17 -fsanitize=undefined,thread $*.c -o $*.tsan $(LD_FLAGS)

clean.%:
	$(RM) $*
