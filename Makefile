CC = gcc
TARGET = demo.exe
SRCS = main.c math_func.c
OBJS = $(SRCS:.c=.o)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) -c $< -o $@

clean:
	del $(OBJS) $(TARGET)
