# Makefile for the user-space application component of simple-device-driver

CC = gcc
CFLAGS = -Wall -Wextra -g -I.
LDFLAGS =
TARGET = simple_device_driver_app
SOURCES = main.c
HEADERS = simple_device_driver.h

OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJECTS)

.PHONY: all clean