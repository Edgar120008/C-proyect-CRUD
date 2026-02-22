#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ncurses.h>
#include <openssl/evp.h>
#include <openssl/sha.h>

#define ARCHIVO_ENTRADA "entrada.txt"
#define ARCHIVO_SALIDA "salida.txt"

// Estructuras de datos
typedef struct {
    char nombre[50];
    int id;
    char contrasena[50];
} Usuario;

typedef struct {
    int id;
    char placa[20];
    char marca[20];
    char modelo[20];
    int id_usuario;
} Automovil;

typedef struct {
    int id_usuario;
    int id_auto;
    char pieza[3][50];
    char fecha[50];
} Cita;

// Declaraciones de funciones
void init_colors();
void mostrarMenuPrincipal(WINDOW *menu_win, WINDOW *log_win);
void mostrarMenuSecundario(int id_usuario, WINDOW *menu_win, WINDOW *log_win);
void encriptarContraseña(const char *input, char *output);
void enviarMensaje(char *mensaje, WINDOW *log_win);
void registrarUsuario(WINDOW *menu_win, WINDOW *log_win);
int iniciarSesion(WINDOW *menu_win, WINDOW *log_win);
void registrarAutomovil(int id_usuario, WINDOW *menu_win, WINDOW *log_win);
void verAutos(int id_usuario, WINDOW *menu_win, WINDOW *log_win);
void agendarCita(int id_usuario, WINDOW *menu_win, WINDOW *log_win);
void verCitas(int id_usuario, WINDOW *menu_win, WINDOW *log_win);

// Inicializar colores
void init_colors() {
    start_color();
    init_pair(1, COLOR_RED, COLOR_BLACK);
    init_pair(2, COLOR_GREEN, COLOR_BLACK);
    init_pair(3, COLOR_YELLOW, COLOR_BLACK);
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
    FILE *archivo = fopen(ARCHIVO_ENTRADA, "a");
    if (archivo == NULL) {
        wprintw(log_win, "No se pudo abrir el archivo de entrada\n");
        wrefresh(log_win);
        return;
    }
    fprintf(archivo, "%s\n", mensaje);
    fclose(archivo);

    sleep(2); // Esperar a que el servidor procese el mensaje

    archivo = fopen(ARCHIVO_SALIDA, "r");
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
    remove(ARCHIVO_SALIDA);
    wrefresh(log_win);
}

void registrarUsuario(WINDOW *menu_win, WINDOW *log_win) {
    Usuario usuario;
    char buffer[1024];
    char encriptada[65];

    echo(); // Activar el eco para que se muestren los caracteres
    int input_start_y = (LINES / 2) - 6; // Posicionar las entradas en la mitad de la pantalla
    mvwprintw(menu_win, input_start_y, 1, "Ingrese el ID del usuario: ");
    wrefresh(menu_win);
    wscanw(menu_win, "%d", &usuario.id);
    mvwprintw(menu_win, input_start_y + 1, 1, "Ingrese el nombre del usuario: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, usuario.nombre, sizeof(usuario.nombre) - 1);
    mvwprintw(menu_win, input_start_y + 2, 1, "Ingrese la contraseña del usuario: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, usuario.contrasena, sizeof(usuario.contrasena) - 1);
    noecho(); // Desactivar el eco para que no se muestren los caracteres

    encriptarContraseña(usuario.contrasena, encriptada);  // Encriptar la contraseña
    sprintf(buffer, "REGISTRAR_USUARIO %d %s %s", usuario.id, usuario.nombre, encriptada);
    enviarMensaje(buffer, log_win);
}

int iniciarSesion(WINDOW *menu_win, WINDOW *log_win) {
    Usuario usuario;
    FILE *archivo;
    char buffer[1024];
    int id;
    char contrasena[65]; // Ajuste la longitud de la cadena para comparar
    char encriptada[65];

    echo(); // Activar el eco para que se muestren los caracteres
    int input_start_y = (LINES / 2) - 6; // Posicionar las entradas en la mitad de la pantalla
    mvwprintw(menu_win, input_start_y, 1, "Ingrese el ID del usuario: ");
    wrefresh(menu_win);
    wscanw(menu_win, "%d", &usuario.id);
    mvwprintw(menu_win, input_start_y + 1, 1, "Ingrese la contraseña del usuario: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, usuario.contrasena, sizeof(usuario.contrasena) - 1);
    noecho(); // Desactivar el eco para que no se muestren los caracteres

    encriptarContraseña(usuario.contrasena, encriptada);  // Encriptar la contraseña ingresada

    archivo = fopen("usuarios.txt", "r");
    if (archivo == NULL) {
        mvwprintw(menu_win, input_start_y + 2, 1, "No se pudo abrir el archivo de usuarios\n");
        wrefresh(menu_win);
        return -1;
    }

    while (fgets(buffer, sizeof(buffer), archivo)) {
        sscanf(buffer, "%d %49s %64s", &id, usuario.nombre, contrasena);  // Ajuste de longitud
        if (id == usuario.id && strncmp(encriptada, contrasena, 64) == 0) {  // Comparar contraseñas encriptadas
            fclose(archivo);
            return usuario.id;
        }
    }

    fclose(archivo);
    mvwprintw(menu_win, input_start_y + 2, 1, "Usuario no encontrado o contraseña incorrecta\n");
    wrefresh(menu_win);
    return -1;
}

void registrarAutomovil(int id_usuario, WINDOW *menu_win, WINDOW *log_win) {
    Automovil automovil;
    char buffer[1024];

    echo(); // Activar el eco para que se muestren los caracteres
    int input_start_y = (LINES / 2) - 6; // Posicionar las entradas en la mitad de la pantalla
    mvwprintw(menu_win, input_start_y, 1, "Ingrese el ID del auto: ");
    wrefresh(menu_win);
    wscanw(menu_win, "%d", &automovil.id);
    mvwprintw(menu_win, input_start_y + 1, 1, "Ingrese la placa del auto: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, automovil.placa, sizeof(automovil.placa) - 1);
    mvwprintw(menu_win, input_start_y + 2, 1, "Ingrese la marca del auto: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, automovil.marca, sizeof(automovil.marca) - 1);
    mvwprintw(menu_win, input_start_y + 3, 1, "Ingrese el modelo del auto: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, automovil.modelo, sizeof(automovil.modelo) - 1);
    noecho(); // Desactivar el eco para que no se muestren los caracteres

    automovil.id_usuario = id_usuario;

    sprintf(buffer, "REGISTRAR_AUTO %d %d %s %s %s", automovil.id, automovil.id_usuario, automovil.placa, automovil.marca, automovil.modelo);
    enviarMensaje(buffer, log_win);
}

void verAutos(int id_usuario, WINDOW *menu_win, WINDOW *log_win) {
    char buffer[1024];
    sprintf(buffer, "VER_AUTOS %d", id_usuario);
    enviarMensaje(buffer, log_win);
}

void agendarCita(int id_usuario, WINDOW *menu_win, WINDOW *log_win) {
    Cita cita;
    char buffer[1024];
    int piezas;

    echo(); // Activar el eco para que se muestren los caracteres
    cita.id_usuario = id_usuario;

    int input_start_y = (LINES / 2) - 6; // Posicionar las entradas en la mitad de la pantalla
    mvwprintw(menu_win, input_start_y, 1, "Ingrese el ID del automóvil: ");
    wrefresh(menu_win);
    wscanw(menu_win, "%d", &cita.id_auto);
    mvwprintw(menu_win, input_start_y + 1, 1, "Ingrese la cantidad de piezas a cambiar (1 a 3): ");
    wrefresh(menu_win);
    wscanw(menu_win, "%d", &piezas);

    for (int i = 0; i < piezas; i++) {
        mvwprintw(menu_win, input_start_y + 2 + i, 1, "Ingrese el nombre de la pieza %d: ", i + 1);
        wrefresh(menu_win);
        wgetnstr(menu_win, cita.pieza[i], sizeof(cita.pieza[i]) - 1);
    }
    for (int i = piezas; i < 3; i++) {
        strcpy(cita.pieza[i], ""); // Limpiar las piezas no usadas
    }

    mvwprintw(menu_win, input_start_y + 5, 1, "Ingrese la fecha de la cita: ");
    wrefresh(menu_win);
    wgetnstr(menu_win, cita.fecha, sizeof(cita.fecha) - 1);
    noecho(); // Desactivar el eco para que no se muestren los caracteres

    sprintf(buffer, "REGISTRAR_CITA %d %d %s %s %s %s", cita.id_usuario, cita.id_auto, cita.pieza[0], cita.pieza[1], cita.pieza[2], cita.fecha);
    enviarMensaje(buffer, log_win);
}

void verCitas(int id_usuario, WINDOW *menu_win, WINDOW *log_win) {
    char buffer[1024];
    sprintf(buffer, "VER_CITAS %d", id_usuario);
    enviarMensaje(buffer, log_win);
}

void mostrarMenuPrincipal(WINDOW *menu_win, WINDOW *log_win) {
    int opcion;
    int id_usuario = -1;
    int ch; // Variable para almacenar la tecla presionada

    char *opciones[] = {
        "Registrar Usuario",
        "Iniciar Sesion",
        "Salir"
    };
    int seleccion = 0;
    int n_opciones = sizeof(opciones) / sizeof(char *);

    keypad(menu_win, TRUE); // Habilitar la captura de teclas especiales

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
                    registrarUsuario(menu_win, log_win);
                } else if (seleccion == 1) {
                    id_usuario = iniciarSesion(menu_win, log_win);
                    if (id_usuario != -1) {
                        mostrarMenuSecundario(id_usuario, menu_win, log_win);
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

void mostrarMenuSecundario(int id_usuario, WINDOW *menu_win, WINDOW *log_win) {
    int opcion;
    int ch; // Variable para almacenar la tecla presionada

    char *opciones[] = {
        "Registrar Automovil",
        "Ver Autos Registrados",
        "Agendar Cita",
        "Ver Citas",
        "Salir"
    };
    int seleccion = 0;
    int n_opciones = sizeof(opciones) / sizeof(char *);

    keypad(menu_win, TRUE); // Habilitar la captura de teclas especiales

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
                        registrarAutomovil(id_usuario, menu_win, log_win);
                        break;
                    case 1:
                        verAutos(id_usuario, menu_win, log_win);
                        break;
                    case 2:
                        agendarCita(id_usuario, menu_win, log_win);
                        break;
                    case 3:
                        verCitas(id_usuario, menu_win, log_win);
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

    // Habilitar el soporte para el mouse
    mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL);

    // Mostrar el menú principal
    mostrarMenuPrincipal(menu_win, log_win);

    // Limpiar y cerrar Ncurses
    delwin(menu_win);
    delwin(log_win);
    endwin();

    return 0;
}


