#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ncurses.h>
#include <openssl/evp.h>
#include <openssl/sha.h>

#define ARCHIVO_ADMIN "admin_entrada.txt"
#define ARCHIVO_ADMIN_SALIDA "admin_salida.txt"

// Estructuras de datos
typedef struct {
    int id;
    char nombre[50];
    char contrasena[50];
} Admin;

typedef struct {
    char nombre_pieza[50];
    int cantidad;
} Pieza;

// Declaraciones de funciones
void init_colors();
void mostrarMenuPrincipalAdmin(WINDOW *menu_win, WINDOW *log_win);
void mostrarMenuSecundarioAdmin(int id_admin, WINDOW *menu_win, WINDOW *log_win);
void encriptarContraseña(const char *input, char *output);
void enviarMensaje(char *mensaje, WINDOW *log_win);
void registrarAdmin(WINDOW *menu_win, WINDOW *log_win);
int iniciarSesionAdmin(WINDOW *menu_win, WINDOW *log_win);
void registrarPieza(WINDOW *menu_win, WINDOW *log_win);
void verUsuarios(WINDOW *log_win);
void verAutos(WINDOW *log_win);
void verCitas(WINDOW *log_win);

// Inicializar colores
void init_colors() {
    start_color();
    init_pair(1, COLOR_RED, COLOR_BLACK);
    init_pair(2, COLOR_GREEN, COLOR_BLACK);
    init_pair(3, COLOR_YELLOW, COLOR_BLACK);
    init_pair(4, COLOR_WHITE, COLOR_BLUE); // Define a new color pair for navy blue background
}

void encriptarContraseña(const char *input, char *output) {
    EVP_MD_CTX *mdctx;
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len;

    mdctx = EVP_MD_CTX_new();
    EVP_DigestInit_ex(mdctx, EVP_sha256(), NULL);
    EVP_DigestUpdate(mdctx, input, strlen(input));
    EVP_DigestFinal_ex(mdctx, hash, &hash_len);
    EVP_MD_CTX_free(mdctx);

    for (unsigned int i = 0; i < hash_len; i++) {
        sprintf(output + (i * 2), "%02x", hash[i]);
    }
    output[hash_len * 2] = 0;
}

void enviarMensaje(char *mensaje, WINDOW *log_win) {
    FILE *archivo = fopen(ARCHIVO_ADMIN, "a");
    if (archivo == NULL) {
        wprintw(log_win, "No se pudo abrir el archivo de entrada\n");
        wrefresh(log_win);
        return;
    }
    fprintf(archivo, "%s\n", mensaje);
    fclose(archivo);

    sleep(2); // Esperar a que el servidor procese el mensaje

    archivo = fopen(ARCHIVO_ADMIN_SALIDA, "r");
    if (archivo == NULL) {
        wprintw(log_win, "No se pudo abrir el archivo de salida\n");
        wrefresh(log_win);
        return;
    }
    char buffer[1024];

    // Limpiar la ventana de registro antes de mostrar la nueva respuesta
    wclear(log_win);
    box(log_win, 0, 0);

    while (fgets(buffer, sizeof(buffer), archivo)) {
        wprintw(log_win, "Respuesta del servidor: %s", buffer);
    }
    fclose(archivo);
    remove(ARCHIVO_ADMIN_SALIDA);
    wrefresh(log_win);
}

void registrarAdmin(WINDOW *menu_win, WINDOW *log_win) {
    Admin admin;
    char buffer[1024];
    char encriptada[65];

    echo(); // Activar el eco para que se muestren los caracteres
    int input_start_y = (LINES / 2) - 6; // Posicionar las entradas en la mitad de la pantalla
    mvwprintw(menu_win, input_start_y, 1, "Ingrese el ID del administrador: ");
    wrefresh(menu_win);
    wscanw(menu_win, "%d", &admin.id);
    mvwprintw(menu_win, input_start_y + 1, 1, "Ingrese el nombre del administrador: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, admin.nombre, sizeof(admin.nombre) - 1);
    mvwprintw(menu_win, input_start_y + 2, 1, "Ingrese la contraseña del administrador: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, admin.contrasena, sizeof(admin.contrasena) - 1);
    noecho(); // Desactivar el eco para que no se muestren los caracteres

    encriptarContraseña(admin.contrasena, encriptada);  // Encriptar la contraseña
    sprintf(buffer, "REGISTRAR_ADMIN %d %s %s", admin.id, admin.nombre, encriptada);
    enviarMensaje(buffer, log_win); // Usar log_win para mostrar las respuestas
}

int iniciarSesionAdmin(WINDOW *menu_win, WINDOW *log_win) {
    Admin admin;
    FILE *archivo;
    char buffer[1024];
    int id;
    char contrasena[65]; // Ajustar longitud de la cadena para comparar
    char encriptada[65];

    echo(); // Activar el eco para que se muestren los caracteres
    int input_start_y = (LINES / 2) - 6; // Posicionar las entradas en la mitad de la pantalla
    mvwprintw(menu_win, input_start_y, 1, "Ingrese el ID del administrador: ");
    wrefresh(menu_win);
    wscanw(menu_win, "%d", &admin.id);
    mvwprintw(menu_win, input_start_y + 1, 1, "Ingrese la contraseña del administrador: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, admin.contrasena, sizeof(admin.contrasena) - 1);
    noecho(); // Desactivar el eco para que no se muestren los caracteres

    encriptarContraseña(admin.contrasena, encriptada);  // Encriptar la contraseña ingresada

    archivo = fopen("administradores.txt", "r");
    if (archivo == NULL) {
        mvwprintw(menu_win, input_start_y + 2, 1, "No se pudo abrir el archivo de administradores\n");
        wrefresh(menu_win);
        return -1;
    }

    while (fgets(buffer, sizeof(buffer), archivo)) {
        sscanf(buffer, "%d %49s %64s", &id, admin.nombre, contrasena);  // Ajuste de longitud
        if (id == admin.id && strncmp(encriptada, contrasena, 64) == 0) {  // Comparar contraseñas encriptadas
            fclose(archivo);
            return admin.id;
        }
    }

    fclose(archivo);
    mvwprintw(menu_win, input_start_y + 2, 1, "Administrador no encontrado o contraseña incorrecta\n");
    wrefresh(menu_win);
    return -1;
}

void registrarPieza(WINDOW *menu_win, WINDOW *log_win) {
    Pieza pieza;
    char buffer[1024];

    echo(); // Activar el eco para que se muestren los caracteres
    int input_start_y = (LINES / 2) - 6; // Posicionar las entradas en la mitad de la pantalla
    mvwprintw(menu_win, input_start_y, 1, "Ingrese el nombre de la pieza: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, pieza.nombre_pieza, sizeof(pieza.nombre_pieza) - 1);
    mvwprintw(menu_win, input_start_y + 1, 1, "Ingrese la cantidad: ");
    wrefresh(menu_win);
    wscanw(menu_win, "%d", &pieza.cantidad);
    noecho(); // Desactivar el eco para que no se muestren los caracteres

    sprintf(buffer, "REGISTRAR_PIEZA %s %d", pieza.nombre_pieza, pieza.cantidad);
    enviarMensaje(buffer, log_win); // Usar log_win para mostrar las respuestas
}

void verUsuarios(WINDOW *log_win) {
    enviarMensaje("VER_USUARIOS", log_win); // Usar log_win para mostrar las respuestas
}

void verAutos(WINDOW *log_win) {
    enviarMensaje("VER_AUTOS", log_win); // Usar log_win para mostrar las respuestas
}

void verCitas(WINDOW *log_win) {
    enviarMensaje("VER_CITAS", log_win); // Usar log_win para mostrar las respuestas
}

void mostrarMenuPrincipalAdmin(WINDOW *menu_win, WINDOW *log_win) {
    int opcion, id_admin = -1;
    int ch; // Variable para almacenar la tecla presionada

    char *opciones[] = {
        "Registrar Administrador",
        "Iniciar Sesion como Administrador",
        "Salir"
    };
    int seleccion = 0;
    int n_opciones = sizeof(opciones) / sizeof(char *);

    keypad(menu_win, TRUE); // Habilitar la captura de teclas especiales

    // Establecer el color de fondo de las ventanas
    wbkgd(menu_win, COLOR_PAIR(4));
        wbkgd(log_win, COLOR_PAIR(4));

    while (1) {
        // Limpiar la ventana
        wclear(menu_win);
        box(menu_win, 0, 0);

        // Mostrar las opciones del menú
        for (int i = 0; i < n_opciones; i++) {
            if (i == seleccion)
                wattron(menu_win, A_REVERSE); // Resaltar la opción seleccionada
            mvwprintw(menu_win, i + 1, 1, opciones[i]);
            wattroff(menu_win, A_REVERSE);
        }
        mvwprintw(menu_win, n_opciones + 1, 1, "Seleccione una opcion (presione 'q' para salir): ");
        wrefresh(menu_win);

        // Leer la tecla presionada
        ch = wgetch(menu_win);
        switch (ch) {
            case KEY_UP:
                seleccion = (seleccion - 1 + n_opciones) % n_opciones;
                break;
            case KEY_DOWN:
                seleccion = (seleccion + 1) % n_opciones;
                break;
            case 10: // Enter key
                if (seleccion == 2) { // Salir
                    endwin();
                    return;
                }
                // Lógica para las otras opciones
                if (seleccion == 0) {
                    registrarAdmin(menu_win, log_win);
                } else if (seleccion == 1) {
                    id_admin = iniciarSesionAdmin(menu_win, log_win);
                    if (id_admin != -1) {
                        mostrarMenuSecundarioAdmin(id_admin, menu_win, log_win);
                    }
                }
                break;
            case 'q':
                endwin();
                return;
            default:
                mvwprintw(menu_win, n_opciones + 2, 1, "Opcion invalida");
        }
    }
}

void mostrarMenuSecundarioAdmin(int id_admin, WINDOW *menu_win, WINDOW *log_win) {
    int opcion;
    int ch; // Variable para almacenar la tecla presionada

    char *opciones[] = {
        "Ver Usuarios",
        "Ver Autos",
        "Ver Citas",
        "Registrar Pieza",
        "Salir"
    };
    int seleccion = 0;
    int n_opciones = sizeof(opciones) / sizeof(char *);

    keypad(menu_win, TRUE); // Habilitar la captura de teclas especiales

    // Establecer el color de fondo de las ventanas
    wbkgd(menu_win, COLOR_PAIR(4));
    wbkgd(log_win, COLOR_PAIR(4));

    while (1) {
        // Limpiar la ventana
        wclear(menu_win);
        box(menu_win, 0, 0);

        // Mostrar las opciones del menú
        for (int i = 0; i < n_opciones; i++) {
            if (i == seleccion)
                wattron(menu_win, A_REVERSE); // Resaltar la opción seleccionada
            mvwprintw(menu_win, i + 1, 1, opciones[i]);
            wattroff(menu_win, A_REVERSE);
        }
        mvwprintw(menu_win, n_opciones + 1, 1, "Seleccione una opcion (presione 'q' para salir): ");
        wrefresh(menu_win);

        // Leer la tecla presionada
        ch = wgetch(menu_win);
        switch (ch) {
            case KEY_UP:
                seleccion = (seleccion - 1 + n_opciones) % n_opciones;
                break;
            case KEY_DOWN:
                seleccion = (seleccion + 1) % n_opciones;
                break;
            case 10: // Enter key
                switch (seleccion) {
                    case 0:
                        verUsuarios(log_win);
                        break;
                    case 1:
                        verAutos(log_win);
                        break;
                    case 2:
                        verCitas(log_win);
                        break;
                    case 3:
                        registrarPieza(menu_win, log_win);
                        break;
                    case 4:
                        return;
                }
                break;
            case 'q':
                endwin();
                exit(0);
            default:
                mvwprintw(menu_win, n_opciones + 2, 1, "Opcion invalida");
        }
    }
}

int main() {
    // Inicializar Ncurses
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    // Inicializar colores
    init_colors();

    // Crear ventana principal y ventana de registro
    int menu_width = 50;
    int log_width = COLS - menu_width - 2;
    WINDOW *menu_win = newwin(LINES - 2, menu_width, 1, 1);
    WINDOW *log_win = newwin(LINES - 2, log_width, 1, menu_width + 2);
    box(menu_win, 0, 0);
    box(log_win, 0, 0);
    refresh();
    wrefresh(menu_win);
    wrefresh(log_win);

    // Establecer el color de fondo de las ventanas
    wbkgd(menu_win, COLOR_PAIR(4));
    wbkgd(log_win, COLOR_PAIR(4));

    // Habilitar el soporte para el mouse
    mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL);

    // Mostrar el menú principal
    mostrarMenuPrincipalAdmin(menu_win, log_win);

    // Limpiar y cerrar Ncurses
    delwin(menu_win);
    delwin(log_win);
    endwin();

    return 0;
}