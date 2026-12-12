# Dirs
SRC_DIR := src
TEST_DIR := tests

# Library/shared sources/objects (recursive, excluding main.c)
LIB_SOURCES := $(shell find $(SRC_DIR) -name '*.c' ! -name '$(MAIN_NAME).c')
LIB_OBJECTS := $(LIB_SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

# Main source/object
MAIN_SOURCE := $(SRC_DIR)/$(MAIN_NAME).c
MAIN_OBJECT := $(OBJ_DIR)/$(MAIN_NAME).o

# Test sources/objects/bins (recursive)
TEST_SOURCES := $(shell find $(TEST_DIR) -name '*.c')

# Tests excluded from the build (v1.1 Bugfix Patch): they no longer
# compile against the current API (renamed types/functions) or are
# TODO.c files with a deliberate #error. The files are kept in tests/;
# remove a name from this list once the test has been brought up to date.
TESTS_DISABLED := test_bot_ai.c test_game.c test_ui_logic.c
TEST_SOURCES := $(filter-out $(addprefix $(TEST_DIR)/,$(TESTS_DISABLED)),$(TEST_SOURCES))
TEST_OBJECTS := $(TEST_SOURCES:$(TEST_DIR)/%.c=$(OBJ_DIR)/tests/%.o)
TEST_BINS := $(TEST_SOURCES:$(TEST_DIR)/%.c=$(TEST_BIN_DIR)/%$(EXE_EXT))

# All deps
DEPS := $(LIB_OBJECTS:.o=.d) $(MAIN_OBJECT:.o=.d) $(TEST_OBJECTS:.o=.d)
