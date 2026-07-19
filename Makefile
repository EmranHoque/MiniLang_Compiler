# ─── MiniLang Compiler Makefile ────────────────────────────────────────
CC      = gcc
CFLAGS  = -Wall -Wextra -g -I.
TARGET  = minicompiler

SRCS    = lex.yy.c parser.tab.c ast.c symbol_table.c semantic.c codegen.c main.c
HDRS    = ast.h symbol_table.h semantic.h codegen.h parser.tab.h

all: $(TARGET)

# 1. Run Flex
lex.yy.c: lexer.l parser.tab.h
	flex lexer.l

# 2. Run Bison
parser.tab.c parser.tab.h: parser.y
	bison -d parser.y

# 3. Compile everything
$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) -lfl

# ── Test targets ────────────────────────────────────────────────────────
test: $(TARGET)
	@echo "=== Running all test cases ==="
	@for f in testcases/*.ml; do \
	    echo "--- $$f ---"; \
	    ./$(TARGET) $$f 2>&1; \
	    echo ""; \
	done

test1: $(TARGET)
	./$(TARGET) testcases/test1_basic.ml

test2: $(TARGET)
	./$(TARGET) testcases/test2_control.ml

test3: $(TARGET)
	./$(TARGET) testcases/test3_scope.ml

test4: $(TARGET)
	./$(TARGET) testcases/test4_errors.ml

test5: $(TARGET)
	./$(TARGET) testcases/test5_complex.ml

clean:
	rm -f lex.yy.c parser.tab.c parser.tab.h $(TARGET) output.tac *.o

.PHONY: all test test1 test2 test3 test4 test5 clean
