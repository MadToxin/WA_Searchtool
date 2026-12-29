CC = gcc

TARGET = exes/program

SOURCES = code/main.c code/indexer.c code/kronologisoija.c code/categorylisting.c
OBJECTS = $(SOURCES:.c=.o)

all:$(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
