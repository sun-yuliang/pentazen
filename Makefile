#      _____                __    ______
#     / ___ \              / /   /___  /
#    / /__/ /___  ____  __/ /_______/ /    ____  ____
#   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
#  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
# /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
#
# PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
#

# User settings
target = pentazen
debug = false

# Global settings
CXX = g++
CXXFLAGS = -Wall -Wcast-qual -Wextra -fno-exceptions -pedantic -std=c++14
BINDIR = bin

# Target
ifeq ($(target), pattern)
	CPPS = line.cpp main.cpp
	EXE = pattern.exe
	SRCDIR = pattern
endif
ifeq ($(target), pentazen)
	CPPS = board.cpp main.cpp misc.cpp movegen.cpp protocol.cpp search.cpp thread.cpp tt.cpp
	EXE = pentazen.exe
	SRCDIR = pentazen
endif

SRCS = $(addprefix $(SRCDIR)/, $(CPPS))
OBJS = $(addprefix $(SRCDIR)/, $(notdir $(SRCS:.cpp=.o)))
TARGET = $(addprefix $(BINDIR)/, $(EXE))

# Compile flags
ifeq ($(debug), true)
	CXXFLAGS += -g
else
	CXXFLAGS += -DNDEBUG -O3
endif

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -o $@ -c $<

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)
	@mv $(SRCDIR)/*.o $(BINDIR)

all:
	CXXFLAGS += -g
	@-mkdir -p -m 755 $(BINDIR)
	$(TARGET)

clean:
	@rm -f bin/* pattern/*.o pentazen/*.o

.PHONY: all clean
