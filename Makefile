CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude
LDFLAGS = -lz

# Directories
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build
BIN_DIR = bin

# Installation directory
PREFIX = /usr/local
INSTALL_DIR = $(PREFIX)/bin

# Source files
COMMON_SRCS = $(SRC_DIR)/utils.cpp $(SRC_DIR)/script_processor.cpp $(SRC_DIR)/ruby_marshal.cpp
COMMON_OBJS = $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(COMMON_SRCS))

# Executables (without prefix for internal use)
EXECUTABLES_BASE = function_search display_script save_script extract_all_scripts compile_rxdata
# Executables with prefix for installation
EXECUTABLES = $(patsubst %,rmxp_%,$(EXECUTABLES_BASE))
TARGETS = $(patsubst %,$(BIN_DIR)/%,$(EXECUTABLES))

.PHONY: all clean directories install uninstall

all: directories $(TARGETS)

directories:
	@mkdir -p $(BUILD_DIR) $(BIN_DIR)

# Common object files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Executables
$(BIN_DIR)/rmxp_function_search: $(BUILD_DIR)/function_search.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/rmxp_display_script: $(BUILD_DIR)/display_script.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/rmxp_save_script: $(BUILD_DIR)/save_script.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/rmxp_extract_all_scripts: $(BUILD_DIR)/extract_all_scripts.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/rmxp_compile_rxdata: $(BUILD_DIR)/compile_rxdata.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

install: all
	@echo "Installing to $(INSTALL_DIR)..."
	@mkdir -p $(INSTALL_DIR)
	@for exe in $(EXECUTABLES); do \
		install -m 755 $(BIN_DIR)/$$exe $(INSTALL_DIR)/$$exe; \
		echo "  Installed $$exe"; \
	done
	@echo "Installation complete."

uninstall:
	@echo "Uninstalling from $(INSTALL_DIR)..."
	@for exe in $(EXECUTABLES); do \
		rm -f $(INSTALL_DIR)/$$exe; \
		echo "  Removed $$exe"; \
	done
	@echo "Uninstallation complete."

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)

# Dependencies
$(BUILD_DIR)/function_search.o: $(SRC_DIR)/function_search.cpp $(INC_DIR)/utils.hpp $(INC_DIR)/script_processor.hpp
$(BUILD_DIR)/display_script.o: $(SRC_DIR)/display_script.cpp $(INC_DIR)/utils.hpp $(INC_DIR)/script_processor.hpp
$(BUILD_DIR)/save_script.o: $(SRC_DIR)/save_script.cpp $(INC_DIR)/utils.hpp $(INC_DIR)/script_processor.hpp
$(BUILD_DIR)/extract_all_scripts.o: $(SRC_DIR)/extract_all_scripts.cpp $(INC_DIR)/utils.hpp $(INC_DIR)/script_processor.hpp
$(BUILD_DIR)/compile_rxdata.o: $(SRC_DIR)/compile_rxdata.cpp $(INC_DIR)/utils.hpp $(INC_DIR)/script_processor.hpp
$(BUILD_DIR)/utils.o: $(SRC_DIR)/utils.cpp $(INC_DIR)/utils.hpp
$(BUILD_DIR)/script_processor.o: $(SRC_DIR)/script_processor.cpp $(INC_DIR)/script_processor.hpp $(INC_DIR)/utils.hpp
$(BUILD_DIR)/ruby_marshal.o: $(SRC_DIR)/ruby_marshal.cpp $(INC_DIR)/ruby_marshal.hpp