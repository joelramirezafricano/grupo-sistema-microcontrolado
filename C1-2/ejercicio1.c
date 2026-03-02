/*
Enunciado:
1. Se puede calcular el cuadrado de un número N al sumar 
los primeros N números impares.
2. Con esta lógica, el cuadrado del número 7 es la sumatoria 
(∑)de los primeros 7 números impares, 
es decir 1+3+5+7+9+11+13=49
3. Describir una solución para el microcontrolador que calcule 
el cuadrado de un número recibido por puerto serial e imprima 
el resultado por puerto serial.
4.Si se recibe algo diferente a un número entero positivo mayor 
a cero se debe ignorar.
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

#define BUF_SIZE   256

#define BAUD_RATE  115200

static int solo_digitos(const char *s, int len) {
    if (len == 0) return 0;
    for (int i = 0; i < len; i++) {
        if (!isdigit((unsigned char)s[i])) return 0;
    }
    return 1;
}

static long long calcular_cuadrado(int n) {
    long long resultado = 0;
    for (int i = 1; i <= n; i++) {
        resultado += (2 * i - 1); 
    }
    return resultado;
}


static void procesar_mensaje(const char *msg) {

    int llen = strlen(msg);

    if (llen == 0) return;

    if (!solo_digitos(msg, llen)) return;

    int n = atoi(msg);

    if (n <= 0) return;

    long long cuadrado = calcular_cuadrado(n);

    char respuesta[128];
    int rlen = snprintf(respuesta, sizeof(respuesta),
                        "\r\nEl cuadrado de %d es: %lld\r\n",
                        n, cuadrado);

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

    const char *inicio = "Sistema listo. Ingrese un numero entero positivo:\r\n";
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