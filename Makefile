CC = gcc
CFLAGS = -I./src -Wall -Wextra -O2 -m64 -std=c11
LIBS = -lsqlite3 -lcurl
SRC_DIR = src
OBJ_DIR = build
TARGET = $(OBJ_DIR)/student_mgmt.exe

SRCS = $(SRC_DIR)/main.c $(SRC_DIR)/database.c $(SRC_DIR)/ai_service.c
OBJS = $(OBJ_DIR)/main.o $(OBJ_DIR)/database.o $(OBJ_DIR)/ai_service.o

all: $(TARGET)

$(OBJ_DIR):
	@if not exist $(OBJ_DIR) mkdir $(OBJ_DIR)

$(OBJ_DIR)/main.o: $(SRC_DIR)/main.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $(SRC_DIR)/main.c -o $(OBJ_DIR)/main.o

$(OBJ_DIR)/database.o: $(SRC_DIR)/database.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $(SRC_DIR)/database.c -o $(OBJ_DIR)/database.o

$(OBJ_DIR)/ai_service.o: $(SRC_DIR)/ai_service.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $(SRC_DIR)/ai_service.c -o $(OBJ_DIR)/ai_service.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LIBS)

clean:
	@if exist $(OBJ_DIR) del /Q $(OBJ_DIR)\*.o $(OBJ_DIR)\student_mgmt.exe 2>nul || exit 0
	@if exist $(OBJ_DIR) rmdir /S /Q $(OBJ_DIR) 2>nul || exit 0
