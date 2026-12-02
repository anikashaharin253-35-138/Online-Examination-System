# macOS: Apple Clang + CommonCrypto; Linux: OpenSSL; Windows: BCrypt
ifeq ($(OS),Windows_NT)
    CC = gcc
    CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude
    LDLIBS = -lbcrypt
    EXE = .exe
else
    CC = clang
    CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Darwin)
        LDLIBS =
    else
        LDLIBS = -lcrypto
    endif
    EXE =
endif
TARGET = online_exam$(EXE)
SRC = src/main.c src/user.c src/student.c src/teacher.c src/admin.c src/coordinator.c src/validation.c src/security.c src/storage.c
HEADERS = include/app.h include/app_types.h include/validation.h include/security.h include/storage.h
.PHONY: all clean test
all: $(TARGET)
$(TARGET): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDLIBS)
clean:
	rm -f online_exam online_exam.exe tests/integration_test

# C-only integration test runner. The test runner launches the compiled C application.
TEST_TARGET = tests/integration_test
TEST_SRC = tests/integration_test.c

$(TEST_TARGET): $(TEST_SRC)
	$(CC) -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 $(TEST_SRC) -o $(TEST_TARGET)

test: all $(TEST_TARGET)
	./$(TEST_TARGET) "$(CURDIR)/$(TARGET)"

