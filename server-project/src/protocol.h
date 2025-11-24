/*
 * protocol.h
 * Definizione del protocollo applicativo meteo TCP.
 */

#ifndef PROTOCOL_H_
#define PROTOCOL_H_

// Configurazioni di default
#define SERVER_PORT 56700
#define BUFFER_SIZE 512
#define QUEUE_SIZE 5

// Tipi di richiesta
#define RESP_TYPE_TEMP 't' // Temperatura
#define RESP_TYPE_HUM  'h' // Umidità
#define RESP_TYPE_WIND 'w' // Vento
#define RESP_TYPE_PRES 'p' // Pressione

// Codici di stato risposta
#define STATUS_SUCCESS 0
#define STATUS_CITY_NA 1 // Città non disponibile
#define STATUS_INVALID 2 // Richiesta non valida

// Disabilita padding per garantire la dimensione esatta su rete
#pragma pack(push, 1)

// Messaggio Client -> Server
typedef struct {
    char type;        // 't', 'h', 'w', 'p'
    char city[64];    // Nome città
} weather_request_t;

// Messaggio Server -> Client
typedef struct {
    unsigned int status; // 0=OK, 1=NoCity, 2=Invalid
    char type;           // Eco del tipo richiesto
    float value;         // Valore del dato meteo
} weather_response_t;

#pragma pack(pop)

// Funzioni generazione dati (Server)
float get_temperature(void);
float get_humidity(void);
float get_wind(void);
float get_pressure(void);

#endif /* PROTOCOL_H_ */
