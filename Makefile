CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L

TARGET = mypreprocessor
OBJS = main.o preprocessor.o comment_removal.o file_inclusion.o macro_handler.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

main.o: main.c analyzer.h
	$(CC) $(CFLAGS) -c main.c

preprocessor.o: preprocessor.c analyzer.h
	$(CC) $(CFLAGS) -c preprocessor.c

comment_removal.o: comment_removal.c analyzer.h
	$(CC) $(CFLAGS) -c comment_removal.c

file_inclusion.o: file_inclusion.c analyzer.h
	$(CC) $(CFLAGS) -c file_inclusion.c

macro_handler.o: macro_handler.c analyzer.h
	$(CC) $(CFLAGS) -c macro_handler.c

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean

