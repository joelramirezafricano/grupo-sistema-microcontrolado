/*
Enunciado: 4.7.6.3. Analizar traba en JSON
integrantes:
Joel Ramirez
Jose Natera
Jesus Acuña
*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"


#define UART_NUM   UART_NUM_0


#define BUF_SIZE   512


#define BAUD_RATE  115200


static int buscar_valor(const char *json, const char *clave, char *salida, int tam_salida) {
    char patron[64];

    
    snprintf(patron, sizeof(patron), "\"%s\":", clave);

    
    const char *pos = strstr(json, patron);
    if (pos == NULL) return 0; 

    
    pos += strlen(patron);
    while (*pos == ' ') pos++;

    int i = 0;

    if (*pos == '"') {
          pos++;
        while (*pos != '"' && *pos != '\0' && i < tam_salida - 1) {
            salida[i++] = *pos++;
        }
    } else {
     
        while (*pos != ',' && *pos != '}' && *pos != ' ' &&
               *pos != '\0' && i < tam_salida - 1) {
            salida[i++] = *pos++;
        }
    }

    salida[i] = '\0';
    return 1;
}


static int es_numerico(const char *s) {
    if (s == NULL || strlen(s) == 0) return 0;

    int i = 0;
    int puntos = 0;

   
    if (s[0] == '-') i = 1;

    if (s[i] == '\0') return 0;

    for (; s[i] != '\0'; i++) {
        if (s[i] == '.') {
            puntos++;
           
            if (puntos > 1) return 0;
        } else if (!isdigit((unsigned char)s[i])) {
            return 0;
        }
    }
    return 1;
}


static int es_string_valido(const char *s) {
    return (s != NULL && strlen(s) > 0);
}


static void procesar_mensaje(const char *msg) {

    
    char id[64]          = {0};
    char temperatura[32] = {0};
    char humedad[32]     = {0};
    char distancia[32]   = {0};

    char respuesta[256];
    int  rlen;

    
    int tiene_id          = buscar_valor(msg, "ID",          id,          sizeof(id));
    int tiene_temperatura = buscar_valor(msg, "Temperatura", temperatura, sizeof(temperatura));
    int tiene_humedad     = buscar_valor(msg, "Humedad",     humedad,     sizeof(humedad));
    int tiene_distancia   = buscar_valor(msg, "Distancia",   distancia,   sizeof(distancia));

   
    if (!tiene_id || !tiene_temperatura || !tiene_humedad || !tiene_distancia) {

       
        char error[256] = "\r\nERROR - Faltan claves: ";

        if (!tiene_id)          strcat(error, "ID ");
        if (!tiene_temperatura) strcat(error, "Temperatura ");
        if (!tiene_humedad)     strcat(error, "Humedad ");
        if (!tiene_distancia)   strcat(error, "Distancia ");

        strcat(error, "\r\n");
        uart_write_bytes(UART_NUM, error, strlen(error));
        return;
    }

  
    if (!es_string_valido(id)) {
        const char *err = "\r\nERROR - Tipo incorrecto en ID, se esperaba string\r\n";
        uart_write_bytes(UART_NUM, err, strlen(err));
        return;
    }

    
    if (!es_numerico(temperatura)) {
        const char *err = "\r\nERROR - Tipo incorrecto en Temperatura, se esperaba numero\r\n";
        uart_write_bytes(UART_NUM, err, strlen(err));
        return;
    }

    if (!es_numerico(humedad)) {
        const char *err = "\r\nERROR - Tipo incorrecto en Humedad, se esperaba numero\r\n";
        uart_write_bytes(UART_NUM, err, strlen(err));
        return;
    }

    if (!es_numerico(distancia)) {
        const char *err = "\r\nERROR - Tipo incorrecto en Distancia, se esperaba numero\r\n";
        uart_write_bytes(UART_NUM, err, strlen(err));
        return;
    }

    
    rlen = snprintf(respuesta, sizeof(respuesta),
                    "\r\nID: %s | Temperatura: %s | Humedad: %s | Distancia: %s\r\n",
                    id, temperatura, humedad, distancia);

    uart_write_bytes(UART_NUM, respuesta, rlen);
}


void app_main(void) {

    
    uart_config_t cfg = {
        .baud_rate  = BAUD_RATE,                
        .data_bits  = UART_DATA_8_BITS,         
        .parity     = UART_PARITY_DISABLE,      
        .stop_bits  = UART_STOP_BITS_1,         
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE, 
    };
    uart_param_config(UART_NUM, &cfg);

    
    uart_driver_install(UART_NUM, BUF_SIZE * 2, 0, 0, NULL, 0);

    
    const char *inicio = "Analizador JSON listo. Esperando tramas...\r\n";
    uart_write_bytes(UART_NUM, inicio, strlen(inicio));

    uint8_t buf[BUF_SIZE];  
    char    linea[BUF_SIZE];
    int     linea_pos = 0; 

    while (1) {
        
        int len = uart_read_bytes(UART_NUM, buf, sizeof(buf) - 1,
                                  100 / portTICK_PERIOD_MS);

        if (len > 0) {
            
            for (int i = 0; i < len; i++) {
                char c = (char)buf[i];

                if (c == '\r' || c == '\n') continue;

                
                if (linea_pos < BUF_SIZE - 1) {
                    linea[linea_pos++] = c;
                } else {
                    
                    linea_pos = 0;
                }
            }
        } else {
           
            if (linea_pos > 0) {
                linea[linea_pos] = '\0'; 
                procesar_mensaje(linea);
                linea_pos = 0;          
            }
        }
    }
}