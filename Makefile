TARGET = mypreprocessor
OBJS = main.o preprocessor.o comment_removal.o file_inclusion.o macro_handler.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $ main.o preprocessor.o comment_removal.o file_inclusion.o macro_handler.o -o mypreprocessor

main.o: main.c
	$(CC) $ -c main.c

preprocessor.o: preprocessor.c
	$(CC) $ -c preprocessor.c

comment_removal.o: comment_removal.c
	$(CC) $ -c comment_removal.c

file_inclusion.o: file_inclusion.c
	$(CC) $ -c file_inclusion.c

macro_handler.o: macro_handler.c
	$(CC) $ -c macro_handler.c

clean:
	@echo "Cleaning up..."
	rm -r *.o mypreprocessor

