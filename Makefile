CC     = gcc
CFLAGS = -Wall -ansi -pedantic

SRCS = main.c utils.c symbol_table.c code.c parser.c \
       first_pass.c second_pass.c output.c

OBJS = $(SRCS:.c=.o)
TARGET = assembler

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
