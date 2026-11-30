# CampusRideShare Makefile  (works on Linux and on Windows with MinGW/MSYS2)
#   make        build the library and the program
#   make run    build and run
#   make clean  remove build files (the .txt data files are kept)
# On Windows use:  mingw32-make   (instead of make)

CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -g

LIBSRC = users.c rides.c bookings.c
LIBOBJ = $(LIBSRC:.c=.o)

ifeq ($(OS),Windows_NT)
    # Windows: a dynamic library is a .dll
    LIB     = libride.dll
    TARGET  = rideshare.exe
    LDEXTRA =
    RUN     = rideshare.exe
    CLEAN   = del /Q *.o $(LIB) $(TARGET) 2>nul
else
    # Linux: a dynamic library is a .so
    LIB     = libride.so
    TARGET  = rideshare
    LDEXTRA = -Wl,-rpath,'$$ORIGIN'
    RUN     = ./rideshare
    CLEAN   = rm -f *.o $(LIB) $(TARGET)
endif

all: $(TARGET)

# Library objects must be position-independent (-fPIC)
%.o: %.c ride.h
	$(CC) $(CFLAGS) -fPIC -c $< -o $@

# Dynamically linked library
$(LIB): $(LIBOBJ)
	$(CC) -shared -o $@ $^

# Program linked against the library
$(TARGET): main.o $(LIB)
	$(CC) -o $@ main.o -L. -lride $(LDEXTRA)

run: $(TARGET)
	$(RUN)

clean:
	-$(CLEAN)

.PHONY: all run clean
