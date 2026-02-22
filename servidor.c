#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#define ARCHIVO_ENTRADA "entrada.txt"
#define ARCHIVO_SALIDA "salida.txt"
#define ARCHIVO_ADMIN "admin_entrada.txt"
#define ARCHIVO_ADMIN_SALIDA "admin_salida.txt"
#define ARCHIVO_CITAS "citas.txt"

void guardarEnArchivo(const char *filename, const char *data) {
    FILE *archivo = fopen(filename, "a");
    if (archivo == NULL) {
        printf("No se pudo abrir el archivo\n");
        return;
    }
    fprintf(archivo, "%s\n", data);
    fclose(archivo);
}

void leerArchivo(const char *filename, const char *archivo_salida) {
    FILE *archivo = fopen(filename, "r");
    if (archivo == NULL) {
        printf("No se pudo abrir el archivo\n");
        return;
    }
    FILE *archivo_salida_f = fopen(archivo_salida, "w");
    if (archivo_salida_f == NULL) {
        printf("No se pudo abrir el archivo de salida\n");
        fclose(archivo);
        return;
    }
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), archivo)) {
        fprintf(archivo_salida_f, "%s", buffer);
    }
    fclose(archivo);
    fclose(archivo_salida_f);
}

void actualizarStock(const char *pieza, int cantidad) {
    FILE *archivo = fopen("stock_temp.txt", "w");
    FILE *archivo_stock = fopen("stock.txt", "r");
    char buffer[1024];
    char pieza_nombre[50];
    int pieza_cantidad;
    
    if (archivo == NULL || archivo_stock == NULL) {
        printf("No se pudo abrir el archivo\n");
        return;
    }
    
    while (fgets(buffer, sizeof(buffer), archivo_stock)) {
        sscanf(buffer, "%49s %d", pieza_nombre, &pieza_cantidad);
        if (strcmp(pieza, pieza_nombre) == 0) {
            pieza_cantidad -= cantidad;
        }
        fprintf(archivo, "%s %d\n", pieza_nombre, pieza_cantidad);
    }
    
    fclose(archivo);
    fclose(archivo_stock);
    remove("stock.txt");
    rename("stock_temp.txt", "stock.txt");
}

void *manejarCliente(void *arg) {
    char buffer[1024];
    while (1) {
        FILE *archivo_entrada = fopen(ARCHIVO_ENTRADA, "r");
        if (archivo_entrada == NULL) {
            sleep(2);
            continue;
        }

        while (fgets(buffer, sizeof(buffer), archivo_entrada)) {
            printf("Solicitud recibida: %s\n", buffer);
            if (strncmp(buffer, "REGISTRAR_USUARIO", 17) == 0) {
                guardarEnArchivo("usuarios.txt", buffer + 18);
            } else if (strncmp(buffer, "REGISTRAR_AUTO", 14) == 0) {
                guardarEnArchivo("automoviles.txt", buffer + 15);
            } else if (strncmp(buffer, "REGISTRAR_CITA", 14) == 0) {
                char pieza[3][50];
                int id_usuario, id_auto;
                char fecha[50];

                sscanf(buffer + 15, "%d %d %s %s %s %s", &id_usuario, &id_auto, pieza[0], pieza[1], pieza[2], fecha);
                
                for (int i = 0; i < 3; i++) {
                    if (strlen(pieza[i]) > 0) {
                        actualizarStock(pieza[i], 1);
                    }
                }
                
                guardarEnArchivo(ARCHIVO_CITAS, buffer + 15);
            } else if (strncmp(buffer, "VER_AUTOS", 9) == 0) {
                int id_usuario;
                sscanf(buffer + 10, "%d", &id_usuario);

                FILE *archivo_autos = fopen("automoviles.txt", "r");
                if (archivo_autos == NULL) {
                    printf("No se pudo abrir el archivo de automóviles\n");
                    continue;
                }

                char auto_buffer[1024];
                while (fgets(auto_buffer, sizeof(auto_buffer), archivo_autos)) {
                    int id_auto_usuario;
                    char placa[20], marca[20], modelo[20];
                    sscanf(auto_buffer, "%d %d %19s %19s %19s", &id_auto_usuario, &id_auto_usuario, placa, marca, modelo);
                    if (id_auto_usuario == id_usuario) {
                        guardarEnArchivo(ARCHIVO_SALIDA, auto_buffer);
                    }
                }
                fclose(archivo_autos);
            } else if (strncmp(buffer, "VER_CITAS", 9) == 0) {
                int id_usuario;
                sscanf(buffer + 10, "%d", &id_usuario);

                FILE *archivo_citas = fopen("citas.txt", "r");
                if (archivo_citas == NULL) {
                    printf("No se pudo abrir el archivo de citas\n");
                    continue;
                }

                char cita_buffer[1024];
                while (fgets(cita_buffer, sizeof(cita_buffer), archivo_citas)) {
                    int cita_id_usuario, id_auto;
                    char pieza1[50], pieza2[50], pieza3[50], fecha[50];
                    sscanf(cita_buffer, "%d %d %49s %49s %49s %49s", &cita_id_usuario, &id_auto, pieza1, pieza2, pieza3, fecha);
                    if (cita_id_usuario == id_usuario) {
                        guardarEnArchivo(ARCHIVO_SALIDA, cita_buffer);
                    }
                }
                fclose(archivo_citas);
            }
            guardarEnArchivo(ARCHIVO_SALIDA, "OK\n");
        }
        fclose(archivo_entrada);
        remove(ARCHIVO_ENTRADA);
        sleep(2);
    }
    return NULL;
}

void *manejarAdmin(void *arg) {
    char buffer[1024];
    while (1) {
        FILE *archivo_admin = fopen(ARCHIVO_ADMIN, "r");
        if (archivo_admin == NULL) {
            sleep(2);
            continue;
        }

        while (fgets(buffer, sizeof(buffer), archivo_admin)) {
            printf("Solicitud de admin recibida: %s\n", buffer);
            if (strncmp(buffer, "REGISTRAR_ADMIN", 15) == 0) {
                guardarEnArchivo("administradores.txt", buffer + 16);
            } else if (strncmp(buffer, "REGISTRAR_PIEZA", 15) == 0) {
                guardarEnArchivo("stock.txt", buffer + 16);
            } else if (strncmp(buffer, "VER_USUARIOS", 12) == 0) {
                leerArchivo("usuarios.txt", ARCHIVO_ADMIN_SALIDA);
            } else if (strncmp(buffer, "VER_AUTOS", 9) == 0) {
                leerArchivo("automoviles.txt", ARCHIVO_ADMIN_SALIDA);
            } else if (strncmp(buffer, "VER_CITAS", 9) == 0) {
                leerArchivo("citas.txt", ARCHIVO_ADMIN_SALIDA);
            }
            guardarEnArchivo(ARCHIVO_ADMIN_SALIDA, "OK\n");
        }
        fclose(archivo_admin);
        remove(ARCHIVO_ADMIN);
        sleep(2);
    }
    return NULL;
}

int main() {
    pthread_t hilo_cliente, hilo_admin;
    pthread_create(&hilo_cliente, NULL, manejarCliente, NULL);
    pthread_create(&hilo_admin, NULL, manejarAdmin, NULL);
    pthread_join(hilo_cliente, NULL);
    pthread_join(hilo_admin, NULL);
    return 0;
}
