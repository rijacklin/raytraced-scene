# To detect OS
UNAME_S := $(shell uname -s)

CXX = g++
CXXFLAGS = -g -w -std=c++11

# macOS 
ifeq ($(UNAME_S),Darwin)
	CXXFLAGS += -lglfw -lGLEW -framework OpenGL -framework GLUT
endif

# Linux
ifeq ($(UNAME_S),Linux)
	CXXFLAGS += -lglfw -lGLEW -lGL -lGLU -lglut
endif

INCLUDE_DIR = ./include
SRC_DIR = ./src

CXXFLAGS += -I$(INCLUDE_DIR)

TARGET = main
OUT_DIR = ./out

LOCAL_SRC = main.cpp
SHARED_SRC = $(SRC_DIR)/utils.cpp

LOCAL_OBJ = $(patsubst %.cpp,$(OUT_DIR)/%.o,$(LOCAL_SRC))
SHARED_OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(OUT_DIR)/%.o,$(SHARED_SRC))

# Combined objects
ALL_OBJ = $(LOCAL_OBJ) $(SHARED_OBJ)

# Default target
all: $(OUT_DIR)/$(TARGET)

# Rule for linking the final executable
$(OUT_DIR)/$(TARGET): $(ALL_OBJ)
	@mkdir -p $(OUT_DIR)
	$(CXX) -o $@ $^ $(CXXFLAGS)

# Rule for compiling local source files to object files
$(OUT_DIR)/%.o: %.cpp
	@mkdir -p $(OUT_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rule for compiling shared source files to object files
$(OUT_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(OUT_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Check output directory exists
$(OUT_DIR):
	@mkdir -p $(OUT_DIR)

clean:
	rm -rf $(OUT_DIR)
