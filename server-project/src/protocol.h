/*
 * protocol.h
 *
 * Header file condiviso tra Client e Server.
 * Contiene le definizioni del protocollo, le strutture dati e i codici di stato.
 */

#ifndef PROTOCOL_H_
#define PROTOCOL_H_

// Parametri condivisi dell'applicazione
#define SERVER_PORT 56700      // Porta richiesta dalla specifica
#define BUFFER_SIZE 512        // Dimensione standard buffer
#define QUEUE_SIZE 5           // Coda connessioni server

// Tipi di richiesta meteo
#define RESP_TYPE_TEMP 't'     // Temperatura
#define RESP_TYPE_HUM  'h'     // Umidità
#define RESP_TYPE_WIND 'w'     // Vento
#define RESP_TYPE_PRES 'p'     // Pressione

// Codici di stato della risposta
#define STATUS_SUCCESS 0       // Successo
#define STATUS_CITY_NA 1       // Città non disponibile
#define STATUS_INVALID 2       // Richiesta non valida

// Struttura del messaggio di richiesta (Client -> Server)
// Usa packing per garantire la dimensione esatta in byte
#pragma pack(push, 1)
typedef struct {
    char type;        // Tipo dati: 't', 'h', 'w', 'p'
    char city[64];    // Nome città (stringa null-terminated)
} weather_request_t;
#pragma pack(pop)

// Struttura del messaggio di risposta (Server -> Client)
#pragma pack(push, 1)
typedef struct {
    unsigned int status;  // Codice stato
    char type;            // Eco del tipo
    float value;          // Valore meteo
} weather_response_t;
#pragma pack(pop)

// Prototipi funzioni server
float get_temperature(void);
float get_humidity(void);
float get_wind(void);
float get_pressure(void);

#endif /* PROTOCOL_H_ */
