CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Werror -Iinclude

BIN_DIR     := bin
SRC_DIR     := src
TEST_DIR    := tests
SCRIPT_DIR  := scripts

APP_BIN     := $(BIN_DIR)/scheduler
TEST_BIN    := $(BIN_DIR)/test_scheduler
ZIP_ARCHIVE := $(BIN_DIR)/CPEOPS - Endterm Project 1 Source.zip

CORE_SRCS   := $(SRC_DIR)/algorithms.c $(SRC_DIR)/cli.c $(SRC_DIR)/render.c
APP_SRCS    := $(CORE_SRCS) $(SRC_DIR)/main.c
TEST_SRCS   := $(SRC_DIR)/algorithms.c $(SRC_DIR)/render.c $(TEST_DIR)/test_scheduler.c

.PHONY: all build run test zip test-kali clean

all: build

build: $(APP_BIN)

$(BIN_DIR):
	@mkdir -p $(BIN_DIR)

$(APP_BIN): $(APP_SRCS) include/scheduler.h | $(BIN_DIR)
	$(CC) $(CFLAGS) $(APP_SRCS) -o $(APP_BIN)

$(TEST_BIN): $(TEST_SRCS) include/scheduler.h | $(BIN_DIR)
	$(CC) $(CFLAGS) $(TEST_SRCS) -o $(TEST_BIN)

run: $(APP_BIN)
	./$(APP_BIN)

test: $(TEST_BIN) $(APP_BIN)
	./$(TEST_BIN)
	./$(TEST_DIR)/test_cli_validation.sh

zip:
	./$(SCRIPT_DIR)/package_zip.sh "$(ZIP_ARCHIVE)"

test-kali:
	./$(SCRIPT_DIR)/test_kali.sh

clean:
	rm -f $(APP_BIN) $(TEST_BIN) "$(ZIP_ARCHIVE)" $(BIN_DIR)/process-scheduling-demo.zip $(SRC_DIR)/*.o $(TEST_DIR)/*.o
