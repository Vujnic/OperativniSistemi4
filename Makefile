
TARGET = domaci4

CC = gcc
CFLAGS = -Wall -pthread


SRCS = domaci4.c


OBJS = $(SRCS:.c=.o)


$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)


%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@


clean:
	rm -f $(TARGET) $(OBJS)


rebuild: clean $(TARGET)


.PHONY: clean rebuild

