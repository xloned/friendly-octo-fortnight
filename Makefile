CXX      := clang++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -pedantic
LDFLAGS  :=

SRC_DIR  := src
BUILD_DIR := build
TARGET   := knapsack

SRCS := $(SRC_DIR)/knapsack.cpp $(SRC_DIR)/main.cpp
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SRCS))

.PHONY: all clean run demo plots report

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp $(SRC_DIR)/knapsack.h | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

run: $(TARGET)
	mkdir -p results
	./$(TARGET)

demo: $(TARGET)
	./$(TARGET) --demo

plots: run
	python3 scripts/visualize.py

report: plots
	python3 scripts/generate_report.py

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
