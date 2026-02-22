
#include <ncurses.h>

int main() {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    // Habilitar el soporte para el mouse
    mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL);

    int ch;
    MEVENT event;
    printw("Haz clic en cualquier lugar (q para salir):\n");
    while ((ch = getch()) != 'q') {
        switch (ch) {
            case KEY_MOUSE:
                if (getmouse(&event) == OK) {
                    if (event.bstate & BUTTON1_CLICKED) {
                        mvprintw(event.y, event.x, "Clic detectado en (%d, %d)", event.y, event.x);
                    }
                }
                break;
            default:
                mvprintw(0, 0, "Tecla no reconocida: %d", ch);
        }
        refresh();
    }

    endwin();
    return 0;
}