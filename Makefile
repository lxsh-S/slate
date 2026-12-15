CC = cc

CFLAGS = -Wall -Wextra -pedantic -std=c99 -Isrc -march=x86-64-v3 -mtune=generic

SRCS = src/main.c \
			 src/file/file.c \
			 src/output/output.c \
			 src/read_input/keyboard.c \
			 src/terminal/terminal.c \
			 src/search/find.c \
			 src/buffer/buffer.c \

OBJS = $(SRCS:.c=.o)

slate: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o slate

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJS) slate

.PHONY: clean
