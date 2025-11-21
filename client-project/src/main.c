/*
 * main.c (Client)
 *
 * Client Meteo TCP - Conforme specifiche esonero 2025-26
 * Compatibile: Windows (MinGW), Linux, macOS
 */

#if defined WIN32
#include <winsock.h>
typedef int socklen_t;
#else
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#include <ctype.h>
#define closesocket close
#endif

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "protocol.h"

#ifndef NO_ERROR
#define NO_ERROR 0
#endif

void clearwinsock() {
#if defined WIN32
    WSACleanup();
#endif
}

void print_usage(const char* prog_name) {
    printf("Usage: %s [-s server] [-p port] -r \"type city\"\n", prog_name);
}

// Maiuscola solo per estetica output, non altera la logica
void capitalize_city(char* city) {
    if (city && strlen(city) > 0) city[0] = toupper((unsigned char)city[0]);
}

int main(int argc, char *argv[]) {
    char server_ip[32] = "127.0.0.1";
    int server_port = SERVER_PORT;
    char request_str[128] = "";
    int r_flag = 0;

    // Parsing argomenti
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) strncpy(server_ip, argv[++i], 31);
        else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) server_port = atoi(argv[++i]);
        else if (strcmp(argv[i], "-r") == 0 && i + 1 < argc) {
            strncpy(request_str, argv[++i], 127);
            r_flag = 1;
        }
    }

    if (!r_flag) {
        print_usage(argv[0]);
        return 0;
    }

    // Estrazione Tipo e Città dalla stringa (es. "t bari")
    char req_type = request_str[0];
    char req_city[64] = "";
    int idx = 1;
    while (request_str[idx] == ' ' && request_str[idx] != '\0') idx++; // Salta spazi
    strncpy(req_city, &request_str[idx], 63);
    req_city[63] = '\0';

#if defined WIN32
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != NO_ERROR) {
        printf("Error at WSAStartup()\n");
        return 0;
    }
#endif

    int my_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (my_socket < 0) {
        printf("Errore creazione socket.\n");
        clearwinsock();
        return -1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    server_addr.sin_addr.s_addr = inet_addr(server_ip);

    if (connect(my_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        printf("Errore connessione al server %s:%d\n", server_ip, server_port);
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    weather_request_t req;
    memset(&req, 0, sizeof(req));
    req.type = req_type;
    strncpy(req.city, req_city, 63);

    if (send(my_socket, (char*)&req, sizeof(req), 0) < 0) {
        printf("Errore invio.\n");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    weather_response_t resp;
    if (recv(my_socket, (char*)&resp, sizeof(resp), 0) <= 0) {
        printf("Errore ricezione.\n");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    // Output richiesto: "Ricevuto risultato dal server ip <ip>. <messaggio>"
    printf("Ricevuto risultato dal server ip %s. ", server_ip);

    if (resp.status != STATUS_SUCCESS) {
        if (resp.status == STATUS_CITY_NA) printf("Città non disponibile\n");
        else if (resp.status == STATUS_INVALID) printf("Richiesta non valida\n");
        else printf("Errore sconosciuto\n");
    } else {
        capitalize_city(req_city);
        switch (resp.type) {
            case 't': printf("%s: Temperatura = %.1f°C\n", req_city, resp.value); break;
            case 'h': printf("%s: Umidità = %.1f%%\n", req_city, resp.value); break;
            case 'w': printf("%s: Vento = %.1f km/h\n", req_city, resp.value); break;
            case 'p': printf("%s: Pressione = %.1f hPa\n", req_city, resp.value); break;
            default: printf("Tipo dati sconosciuto\n");
        }
    }

    closesocket(my_socket);
    clearwinsock();
    return 0;
}
