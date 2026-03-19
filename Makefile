CC     = gcc
CFLAGS = -Wall -Wextra -std=c11

SRCS = main.c buffer.c editor.c render.c terminal.c
OBJS = $(SRCS:.c=.o)

editor: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $<

main.o:     main.c buffer.h editor.h render.h terminal.h
buffer.o:   buffer.c buffer.h
editor.o:   editor.c buffer.h editor.h
render.o:   render.c buffer.h editor.h render.h
terminal.o: terminal.c terminal.h

clean:
	rm -f editor $(OBJS)