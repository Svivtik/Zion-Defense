NAME = geometry_tower
CC = clang
CFLAGS = -std=c11 -Wall -Wextra

# Определение операционной системы
ifeq ($(OS),Windows_NT)
    # Настройки для Windows
    LDFLAGS = -lraylib -lgdi32 -lwinmm
    RM = del /Q /F
    EXT = .exe
else
    # Настройки для Linux
    LDFLAGS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    RM = rm -f
    EXT =
endif

TARGET = $(NAME)$(EXT)

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) main.c -o $(TARGET) $(LDFLAGS)

clean:
	$(RM) $(TARGET)