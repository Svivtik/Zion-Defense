NAME = geometry_tower
CC = clang
RAYLIB_PATH = resource/libs/raylib
CFLAGS = -std=c11 -Wall -Wextra -I$(RAYLIB_PATH)


# Определение операционной системы
ifeq ($(OS),Windows_NT)
    # Настройки для Windows
    LDFLAGS = -lraylib -lgdi32 -lwinmm
    RM = del /Q /F
    EXT = .exe
else
    # Настройки для Linux
    LDFLAGS = -L$(RAYLIB_PATH) -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    RM = rm -f
    EXT =
endif

TARGET = $(NAME)$(EXT)

all: $(TARGET)

$(TARGET): src/main.c
	$(CC) $(CFLAGS) src/main.c -o $(TARGET) $(LDFLAGS)

clean:
	$(RM) $(TARGET)
