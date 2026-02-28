NAME = endgame

CC = clang

CFLAGS = -std=c11 -Wall -Wextra -Werror -Wpedantic
CPPFLAGS = -Iinc -Iresource/libs/raylib/src -Iresource/libs/openssl/build/include

LDFLAGS = -Lresource/libs/raylib/src -Lresource/libs/openssl/build/lib64
LDLIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -lssl -lcrypto

SRC_DIR = src
OBJ_DIR = obj

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

all: $(NAME)

ENDGAME: all

$(NAME): $(OBJS)
	$(CC) $(OBJS) -o $(NAME) $(LDFLAGS) $(LDLIBS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR)

uninstall: clean
	rm -rf $(NAME)

reinstall : uninstall all

.PHONY: all clean uninstall reinstall
