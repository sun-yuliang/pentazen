#      _____                __    ______
#     / ___ \              / /   /___  /
#    / /__/ /___  ____  __/ /_______/ /    ____  ____
#   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
#  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
# /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
#
# PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
#

# Define the compiler and compilation options
CXX = g++
CXXFLAGS = -Wall -Wextra -Wpedantic -fno-exceptions -std=c++14 -O3 -DNDEBUG

# Determine whether to add debugging or optimization options based on the 'debug' variable
ifeq ($(debug), 1)
	CXXFLAGS += -g
	CXXFLAGS := $(filter-out -O3 -DNDEBUG, $(CXXFLAGS))
endif

# Define directories and files related to the 'pentazen' target
PENTAZEN_SRC_DIR = pentazen
PENTAZEN_OBJ_DIR = bin/pentazen
PENTAZEN_BIN = $(PENTAZEN_OBJ_DIR)/pentazen

# Get the list of 'pentazen' source files and generate the corresponding list of object files
PENTAZEN_SOURCES = $(wildcard $(PENTAZEN_SRC_DIR)/*.cpp)
PENTAZEN_OBJECTS = $(addprefix $(PENTAZEN_OBJ_DIR)/, $(notdir $(PENTAZEN_SOURCES:.cpp=.o)))

# Define directories and files related to the 'pattern' target
PATTERN_SRC_DIR = pattern
PATTERN_OBJ_DIR = bin/pattern
PATTERN_BIN = $(PATTERN_OBJ_DIR)/pattern

# Get the list of 'pattern' source files and generate the corresponding list of object files
PATTERN_SOURCES = $(wildcard $(PATTERN_SRC_DIR)/*.cpp)
PATTERN_OBJECTS = $(addprefix $(PATTERN_OBJ_DIR)/, $(notdir $(PATTERN_SOURCES:.cpp=.o)))

# Create the object directories
$(shell mkdir -p $(PENTAZEN_OBJ_DIR))
$(shell mkdir -p $(PATTERN_OBJ_DIR))

# Function to define the rule for generating object files
define object_rule
$(1)/%.o: $(2)/%.cpp
	$(CXX) $(CXXFLAGS) -c $$< -o $$@
endef

# Generate the rules for generating 'pentazen' and 'pattern' object files
$(eval $(call object_rule, $(PATTERN_OBJ_DIR), $(PATTERN_SRC_DIR)))
$(eval $(call object_rule, $(PENTAZEN_OBJ_DIR), $(PENTAZEN_SRC_DIR)))

# Rule for the 'pentazen' target
pentazen: $(PENTAZEN_OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(PENTAZEN_BIN) $(PENTAZEN_OBJECTS)

# Rule for the 'pattern' target
pattern: $(PATTERN_OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(PATTERN_BIN) $(PATTERN_OBJECTS)

# Clean the object directories
clean:
	@rm -rf $(PENTAZEN_OBJ_DIR) $(PATTERN_OBJ_DIR)

# Set the default goal to 'help'
.DEFAULT_GOAL := help

# Help information
help:
	@echo "available targets:"
	@echo "  make pentazen    - compile pentazen engine"
	@echo "  make pattern     - compile pattern generator"
	@echo "  make clean       - clean up generated executable files and .o files"
	@echo "  use debug mode   - make debug=1 <target>"
	@echo "  use release mode - make <target>"
