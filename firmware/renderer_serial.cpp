
#include "renderer.h"
#include <Arduino.h>
#include <string.h>

// Snapshot of the screen from the previous render.
static Cell previous_screen[HEIGHT][WIDTH];

// Tracks whether we've drawn the screen at least once.
static bool first_render = true;

// Prepare the renderer.
void renderer_init() {
    memset(previous_screen, 0, sizeof(previous_screen));
    first_render = true;

    // Clear the host terminal.
    Serial.print("\033[2J");
    Serial.print("\033[H");
}

// Draw the current terminal state.
void renderer_draw(
    Cell screen[HEIGHT][WIDTH],
    int cursor_x,
    int cursor_y
) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {

            bool changed =
                screen[y][x].character != previous_screen[y][x].character ||
                screen[y][x].attributes != previous_screen[y][x].attributes;

            if (first_render || changed) {

                // Move the host terminal's cursor to this cell.
                Serial.printf("\033[%d;%dH", y + 1, x + 1);

                // Reset previous formatting.
                Serial.print("\033[0m");

                unsigned char attributes = screen[y][x].attributes;

                // Apply the cell's formatting.
                if (attributes & ATTR_BOLD) Serial.print("\033[1m");
                if (attributes & ATTR_DIM) Serial.print("\033[2m");
                if (attributes & ATTR_UNDERLINE) Serial.print("\033[4m");
                if (attributes & ATTR_INVERSE) Serial.print("\033[7m");
                // Draw the character.
                Serial.write((uint8_t)screen[y][x].character);

                // Save the cell so we can compare it next time.
                previous_screen[y][x] = screen[y][x];
            }
        }
    }

    first_render = false;

    // Reset formatting and restore the logical cursor position.
    Serial.print("\033[0m");
    Serial.printf("\033[%d;%dH", cursor_y + 1, cursor_x + 1);
}
