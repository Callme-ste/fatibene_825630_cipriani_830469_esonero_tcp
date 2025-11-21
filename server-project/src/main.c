/*
 * main.c (Server)
 *
 * Server Meteo TCP - Conforme specifiche esonero 2025-26
 * Compatibile: Windows (MinGW), Linux, macOS
 */

#if defined WIN32
#include <winsock.h>
// Fix per compilatori Windows datati o MinGW base
typedef int socklen_t;
#else
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#define closesocket close
#endif

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include "protocol.h"

// Fix conflitto definizione NO_ERROR su Windows
#ifndef NO_ERROR
#define NO_ERROR 0
#endif

void clearwinsock() {
#if defined WIN32
    WSACleanup();
#endif
}

// Confronto stringhe case-insensitive cross-platform
int str_case_cmp(const char *s1, const char *s2) {
#if defined WIN32
    return _stricmp(s1, s2);
#else
    return strcasecmp(s1, s2);
#endif
}

// Generazione dati casuali (Range da specifiche)
float get_temperature(void) { return ((float)rand() / RAND_MAX) * 50.0f - 10.0f; } // -10 a 40
float get_humidity(void)    { return ((float)rand() / RAND_MAX) * 80.0f + 20.0f; } // 20 a 100
float get_wind(void)        { return ((float)rand() / RAND_MAX) * 100.0f; }        // 0 a 100
float get_pressure(void)    { return ((float)rand() / RAND_MAX) * 100.0f + 950.0f; } // 950 a 1050

const char* SUPPORTED_CITIES[] = {
    "Bari", "Roma", "Milano", "Napoli", "Torino",
    "Palermo", "Genova", "Bologna", "Firenze", "Venezia", NULL
};

int is_city_supported(const char* city) {
    for (int i = 0; SUPPORTED_CITIES[i] != NULL; i++) {
        if (str_case_cmp(city, SUPPORTED_CITIES[i]) == 0) return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    int port = SERVER_PORT;

    // Parsing porta opzionale
    if (argc > 1) {
        for (int i = 1; i < argc; i++) {
            if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
                port = atoi(argv[++i]);
            }
        }
    }

#if defined WIN32
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != NO_ERROR) {
        printf("Error at WSAStartup()\n");
        return 0;
    }
#endif

    srand((unsigned int)time(NULL));

    int my_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (my_socket < 0) {
        printf("Errore socket.\n");
        clearwinsock();
        return -1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(my_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        printf("Errore bind. Porta %d occupata?\n", port);
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    if (listen(my_socket, QUEUE_SIZE) < 0) {
        printf("Errore listen.\n");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    printf("Server in ascolto sulla porta %d...\n", port);

    while (1) {
        struct sockaddr_in client_addr;
        int client_len = sizeof(client_addr);
        int client_socket;

        client_socket = accept(my_socket, (struct sockaddr*)&client_addr, (socklen_t*)&client_len);
        if (client_socket < 0) continue;

        weather_request_t req;
        int bytes = recv(client_socket, (char*)&req, sizeof(req), 0);

        if (bytes == sizeof(req)) {
            req.city[63] = '\0'; // Sicurezza
            printf("Richiesta '%c %s' dal client ip %s\n",
                   req.type, req.city, inet_ntoa(client_addr.sin_addr));

            weather_response_t resp;
            memset(&resp, 0, sizeof(resp));

            int valid_type = (req.type == 't' || req.type == 'h' || req.type == 'w' || req.type == 'p');

            if (!valid_type) {
                resp.status = STATUS_INVALID;
            } else if (!is_city_supported(req.city)) {
                resp.status = STATUS_CITY_NA;
            } else {
                resp.status = STATUS_SUCCESS;
                resp.type = req.type;
                switch(req.type) {
                    case 't': resp.value = get_temperature(); break;
                    case 'h': resp.value = get_humidity(); break;
                    case 'w': resp.value = get_wind(); break;
                    case 'p': resp.value = get_pressure(); break;
                }
            }
            send(client_socket, (char*)&resp, sizeof(resp), 0);
        }
        closesocket(client_socket);
    }

    closesocket(my_socket);
    clearwinsock();
    return 0;
}
