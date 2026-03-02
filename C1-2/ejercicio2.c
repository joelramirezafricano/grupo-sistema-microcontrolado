/*
Enunciado: 4.7.6.2. Caudalímetro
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

#define UART_NUM        UART_NUM_0
#define BUF_SIZE        256
#define BAUD_RATE       115200   

static int       mayor    = -1;
static int       menor    = -1;
static long long total    = 0;
static int       count    = 0;

static int solo_digitos(const char *s, int len) {
    if (len == 0) return 0;
    for (int i = 0; i < len; i++) {
        if (!isdigit((unsigned char)s[i])) return 0;
    }
    return 1;
}

static void procesar_mensaje(const char *msg) {
    const char *prefijo = "{'caudal': "; 
    int plen = strlen(prefijo);
    int llen = strlen(msg);

    if (strncmp(msg, prefijo, plen) != 0) return;
    if (msg[llen - 1] != '}') return;

    int vlen = llen - plen - 1;
    if (vlen <= 0 || vlen > 2) return;

    char valor_str[4] = {0};
    strncpy(valor_str, msg + plen, vlen);

    if (!solo_digitos(valor_str, vlen)) return;

    int valor = atoi(valor_str);
    if (valor < 0 || valor > 99) return;

    count++;
    total += valor;
    if (mayor == -1 || valor > mayor) mayor = valor;
    if (menor == -1 || valor < menor) menor = valor;

    double promedio = (double)total / count;

    char respuesta[128];
    int rlen = snprintf(respuesta, sizeof(respuesta),
                        "\r\n{'ultimo': %d, 'mayor': %d, 'menor': %d, 'promedio': %.2f}\r\n", 
                        valor, mayor, menor, promedio);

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

    const char *inicio = "Caudalimetro iniciado. Esperando tramas...\r\n";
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