CC = gcc
CFLAGS = -Wall -g
TARGET = smmarble
OBJS = main.o smm_object.o smm_database.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c smm_common.h smm_object.h smm_database.h
	$(CC) $(CFLAGS) -c $< -o $@