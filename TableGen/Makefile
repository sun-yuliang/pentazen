# For mingw-w64 on Windows

CC = g++
MAINSRCS = main.cpp line.cpp
OTHSRCS = 
HEADERS = line.h
SRCS = $(MAINSRCS) $(OTHSRCS)
OBJS = $(SRCS:.cpp=.o)
TARGETS = pbrain-PentaZen-TableGen.exe

CFLAGS = -g -Wall -std=c++11
# CFLAGS = -O3 -std=c++11

%.o: %.cpp
	$(CC) $(CFLAGS) -o $@ -c $<

all: $(TARGETS)

$(TARGETS): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGETS) $(OBJS)
#	rm -f $(OBJS)
	del $(OBJS)

clean:
#	rm -f $(OBJS) $(TARGETS)
	del $(OBJS) $(TARGETS)

.PHONY: all clean
