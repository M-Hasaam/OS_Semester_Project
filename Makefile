CC      = gcc
CFLAGS  = -Wall -Wextra -g
LDFLAGS = -lpthread

SRCS = main.c controller.c ipc.c vehicles.c parking.c traffic.c signals.c output.c
OBJS = $(SRCS:.c=.o)
TARGET = simulation

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) gui

# ── GUI (SFML) — links directly with C simulation objects ────────
# Install SFML dev libs first:
#   sudo apt-get install libsfml-dev
GUI_OBJS = controller.o ipc.o vehicles.o parking.o traffic.o signals.o output.o

gui: gui.cpp $(GUI_OBJS)
	g++ -std=c++17 -O2 -Wall -o gui gui.cpp $(GUI_OBJS) \
	    -lsfml-graphics -lsfml-window -lsfml-system -lpthread

.PHONY: all clean gui
