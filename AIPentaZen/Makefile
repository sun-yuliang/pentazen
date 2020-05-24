# For mingw-w64 on Windows

CC = g++
MAINSRCS = main.cpp
OTHSRCS = board.cpp misc.cpp movegen.cpp protocol.cpp search.cpp thread.cpp tt.cpp
HEADERS = board.h misc.h movegen.h movelist.h protocol.h search.h thread.h tt.h types.h
SRCS = $(MAINSRCS) $(OTHSRCS)
OBJS = $(SRCS:.cpp=.o)
TARGETS = pbrain-PentaZen.exe

# CFLAGS = -g -Wall -std=c++11
CFLAGS = -O3 -std=c++11 -static

%.o: %.cpp
	$(CC) $(CFLAGS) -o $@ -c $<

all: $(TARGETS)

$(TARGETS): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGETS) $(OBJS)
#	del $(OBJS)

clean:
	del $(OBJS) $(TARGETS)

.PHONY: all clean
