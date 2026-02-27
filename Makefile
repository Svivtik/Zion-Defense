NAME = geometry_tower

CC = clang
CFLAGS = -std=c11 -Wall -Wextra -Iinc

SRC_DIR = src
OBJ_DIR = obj

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

ifeq ($(OS),Windows_NT)
    LDFLAGS = -lraylib -lgdi32 -lwinmm
    RM = del /Q /F
    EXT = .exe
    MKDIR = mkdir
else
    LDFLAGS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -lssl -lcrypto
    RM = rm -rf
    EXT =
    MKDIR = mkdir -p
endif

TARGET = $(NAME)$(EXT)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	$(MKDIR) $(OBJ_DIR)

clean:
	$(RM) $(OBJ_DIR)
	$(RM) $(TARGET)

.PHONY: all clean