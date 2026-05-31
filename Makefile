CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -pedantic -g
TARGET := short_url
OBJS := main.o url_service.o storage.o ui.o

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

main.o: main.c url_service.h storage.h ui.h
url_service.o: url_service.c url_service.h
storage.o: storage.c storage.h url_service.h
ui.o: ui.c ui.h storage.h url_service.h

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(OBJS)
