TARGET = redes_t1
SOURCES = main.c
LINUX_FLAGS = $(shell pkg-config linux/if_package.h --libs --cflags)

all:
	gcc $(SOURCES) -o $(TARGET) $(LINUX_FLAGS)