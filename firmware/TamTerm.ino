#include "terminal_core.h"
#include "renderer.h"

TerminalState terminal;
Cell screen[HEIGHT][WIDTH];

void setup() {
    Serial.begin(115200);

    terminal_reset(&terminal, screen);

    delay(500);
}

void loop() {
    while (Serial.available() > 0) {
        char incoming = (char)Serial.read();

        terminal_process_char(&terminal, screen, incoming);
    }
}