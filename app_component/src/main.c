/**
 * @file main.c
 * @brief Ejemplo de uso de la librería HDF5 bare-metal para Zynq
 * 
 * Este archivo está diseñado para ejecutarse en Zynq-7000 bare-metal
 * usando EXCLUSIVAMENTE xil_printf.h para salida por UART.
 * 
 * Características:
 * - Sin printf estándar ni stdio.h
 * - Función hexdump para visualizar buffers
 * - Buffer estático (sin malloc)
 * - Salida por UART a PuTTY
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

/*===========================================================================*/
/*                         INCLUDES                                          */
/*===========================================================================*/

/* Header de Xilinx para xil_printf - ÚNICO INCLUDE EXTERNO */
#include "xil_printf.h"

/* Headers de la librería HDF5 */
#include "HDF5_LIB/hdf5_file.h"
#include "HDF5_LIB/hdf5_utils.h"

/*===========================================================================*/
/*                         TIPOS PARA BARE-METAL                             */
/*===========================================================================*/

/* 
 * uintptr_t: en Zynq bare-metal puede no estar definido.
 * En PC (stdint.h), ya está definido.
 */
#ifndef __UINTPTR_TYPE__
/* Solo definir si no está ya definido por el compilador */
#ifndef _UINTPTR_T_DEFINED
#ifndef __uintptr_t_defined
/* Evitar redefinición en PC donde stdint.h ya lo define */
#endif
#endif
#endif

/*===========================================================================*/
/*                         CONFIGURACIÓN                                     */
/*===========================================================================*/

/**
 * @brief Tamaño máximo del buffer del archivo HDF5
 * 
 * Ajustar según la memoria disponible en tu sistema.
 * Para Zybo-Z20 con 512MB DDR3, puedes usar hasta ~400MB.
 * Para este ejemplo usamos 1MB.
 */
#define HDF5_BUFFER_SIZE    (1024 * 1024)

/**
 * @brief CONFIGURACIÓN DE PRUEBA - CAMBIAR ESTOS VALORES
 * 
 * Modifica estos valores para verificar que el tamaño del archivo
 * cambia correctamente.
 */
#define TEST_TEMP_COUNT     3     /* Número de elementos en temp_data */
#define TEST_ACCEL_COUNT    3       /* Número de elementos en accel_data */

/* Verificación en tiempo de compilación */
#if TEST_TEMP_COUNT > 10000
#error "TEST_TEMP_COUNT demasiado grande para el buffer de datos"
#endif

/*===========================================================================*/
/*                         VARIABLES GLOBALES                                */
/*===========================================================================*/

/**
 * @brief Buffer estático para el archivo HDF5
 * 
 * Se usa memoria estática para evitar malloc en bare-metal.
 * Este buffer simula el "archivo" en memoria antes de escribirlo
 * a SD card, QSPI flash, o enviarlo por red.
 */
static uint8_t g_hdf5_buffer[HDF5_BUFFER_SIZE];

/**
 * @brief Tamaño actual del archivo HDF5 en el buffer
 */
static uint32_t g_hdf5_size = 0;

/*===========================================================================*/
/*                         FUNCIONES DE IMPRESIÓN HEX                        */
/*===========================================================================*/

/**
 * @brief Imprime un número de 32 bits en hexadecimal (8 dígitos)
 * 
 * xil_printf no siempre soporta %08x correctamente, así que
 * implementamos nuestra propia versión.
 * 
 * @param value     Valor a imprimir
 */
static void print_hex32(uint32_t value)
{
    static const char hex_chars[] = "0123456789ABCDEF";
    char buf[9];
    int i;
    
    for (i = 7; i >= 0; i--) {
        buf[i] = hex_chars[value & 0x0F];
        value >>= 4;
    }
    buf[8] = '\0';
    
    xil_printf("%s", buf);
}

/**
 * @brief Imprime un byte en hexadecimal (2 dígitos)
 * 
 * @param byte      Byte a imprimir
 */
static void print_hex_byte(uint8_t byte)
{
    static const char hex_chars[] = "0123456789ABCDEF";
    char buf[3];
    
    buf[0] = hex_chars[(byte >> 4) & 0x0F];
    buf[1] = hex_chars[byte & 0x0F];
    buf[2] = '\0';
    
    xil_printf("%s", buf);
}

/**
 * @brief Imprime un carácter ASCII o '.' si no es imprimible
 * 
 * @param c         Carácter a imprimir
 */
static void print_ascii_char(uint8_t c)
{
    if (c >= 0x20 && c <= 0x7E) {
        xil_printf("%c", c);
    } else {
        xil_printf(".");
    }
}

/**
 * @brief Imprime un buffer en formato hexdump - SIN LÍMITES
 * 
 * Formato de salida (similar a xxd o hexdump -C):
 * 
 *   OFFSET    00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F  |ASCII...........|
 *   00000000  89 48 44 46 0D 0A 1A 0A  00 00 00 00 00 08 08 00  |.HDF............|
 *   00000010  04 00 10 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
 *   ...
 * 
 * Esta función usa SOLO xil_printf() para toda la salida.
 * IMPRIME TODOS LOS BYTES SIN NINGÚN LÍMITE.
 * 
 * @param buf       Puntero al buffer a imprimir
 * @param len       Longitud del buffer en bytes (SE IMPRIMEN TODOS)
 */
void print_hexdump(const uint8_t* buf, uint32_t len)
{
    uint32_t offset;
    uint32_t i;
    uint32_t line_len;
    uint32_t lines_printed = 0;
    uint32_t bytes_printed = 0;
    uint32_t total_lines;
    
    if (buf == NULL || len == 0) {
        xil_printf("(buffer vacio)\r\n");
        return;
    }
    
    /* Calcular total de líneas esperadas */
    total_lines = (len + 15) / 16;
    
    /* Imprimir encabezado */
    xil_printf("\r\n");
    xil_printf("OFFSET    00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F  |ASCII...........|\r\n");
    xil_printf("--------  -----------------------------------------------  |----------------|\r\n");
    
    /* Procesar TODAS las líneas de 16 bytes - SIN LÍMITE */
    for (offset = 0; offset < len; offset += 16) {
        
        /* Calcular cuántos bytes hay en esta línea */
        line_len = len - offset;
        if (line_len > 16) {
            line_len = 16;
        }
        
        /* Imprimir offset (8 dígitos hex) */
        print_hex32(offset);
        xil_printf("  ");
        
        /* Imprimir bytes en hex (primera mitad: 0-7) */
        for (i = 0; i < 8; i++) {
            if (i < line_len) {
                print_hex_byte(buf[offset + i]);
                xil_printf(" ");
                bytes_printed++;
            } else {
                xil_printf("   ");  /* Espacio para bytes faltantes */
            }
        }
        
        xil_printf(" ");  /* Separador entre mitades */
        
        /* Imprimir bytes en hex (segunda mitad: 8-15) */
        for (i = 8; i < 16; i++) {
            if (i < line_len) {
                print_hex_byte(buf[offset + i]);
                xil_printf(" ");
                bytes_printed++;
            } else {
                xil_printf("   ");
            }
        }
        
        xil_printf(" |");
        
        /* Imprimir representación ASCII */
        for (i = 0; i < 16; i++) {
            if (i < line_len) {
                print_ascii_char(buf[offset + i]);
            } else {
                xil_printf(" ");
            }
        }
        
        xil_printf("|\r\n");
        lines_printed++;
        
        /* 
         * IMPORTANTE PARA ZYNQ BARE-METAL:
         * Si el hexdump se "atasca" o trunca, descomentar la siguiente línea
         * para dar tiempo al UART de transmitir cada línea.
         * 
         * En Zynq, puedes usar:
         * - usleep(100);          // Si tienes sleep_usec disponible
         * - for(volatile int d=0; d<10000; d++);  // Delay simple
         */
#ifdef PLATFORM_ZYNQ_BAREMETAL
        /* Delay simple para permitir que el UART transmita */
        {
            volatile int delay;
            for (delay = 0; delay < 5000; delay++) {
                /* Espera activa - ajustar valor según necesidad */
            }
        }
#endif
        
        /* Indicador de progreso cada 64 líneas (1KB) para buffers grandes */
        if (len > 4096 && lines_printed % 64 == 0) {
            xil_printf("... [progreso: %d/%d lineas, %d/%d bytes] ...\r\n",
                       (int)lines_printed, (int)total_lines,
                       (int)bytes_printed, (int)len);
        }
    }
    
    xil_printf("--------  -----------------------------------------------  |----------------|\r\n");
    xil_printf("\r\n");
    xil_printf(">>> RESUMEN HEXDUMP <<<\r\n");
    xil_printf("  Total bytes en buffer: %d\r\n", (int)len);
    xil_printf("  Bytes impresos:        %d\r\n", (int)bytes_printed);
    xil_printf("  Lineas impresas:       %d\r\n", (int)lines_printed);
    xil_printf("  Lineas esperadas:      %d\r\n", (int)total_lines);
    
    /* Verificación de integridad */
    if (bytes_printed == len && lines_printed == total_lines) {
        xil_printf("  Estado: OK - TODOS los bytes fueron impresos\r\n");
    } else {
        xil_printf("  Estado: ERROR - Faltan bytes!\r\n");
        xil_printf("  Faltantes: %d bytes\r\n", (int)(len - bytes_printed));
    }
    xil_printf("\r\n");
}

/*
 * NOTA: La función print_hexdump_summary() ha sido deshabilitada.
 * Ahora siempre se imprimen TODOS los bytes sin omisiones.
 * Si en el futuro necesitas una versión resumida, descomenta el código abajo.
 */

#if 0  /* DESHABILITADO - Ahora siempre imprimimos TODO */
/**
 * @brief Imprime un resumen del buffer (primeros y últimos bytes)
 * 
 * Útil para buffers muy grandes donde no quieres ver todo.
 * 
 * @param buf           Buffer a imprimir
 * @param len           Longitud total
 * @param head_bytes    Bytes a mostrar del inicio
 * @param tail_bytes    Bytes a mostrar del final
 */
void print_hexdump_summary(const uint8_t* buf, uint32_t len, 
                           uint32_t head_bytes, uint32_t tail_bytes)
{
    uint32_t offset;
    uint32_t i;
    uint32_t line_len;
    uint32_t show_head, show_tail;
    
    if (buf == NULL || len == 0) {
        xil_printf("(buffer vacio)\r\n");
        return;
    }
    
    /* Ajustar a múltiplos de 16 */
    show_head = (head_bytes + 15) & ~15U;
    show_tail = (tail_bytes + 15) & ~15U;
    
    if (show_head + show_tail >= len) {
        /* Si el buffer es pequeño, mostrar todo */
        print_hexdump(buf, len);
        return;
    }
    
    xil_printf("\r\n");
    xil_printf("OFFSET    00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F  |ASCII...........|\r\n");
    xil_printf("--------  -----------------------------------------------  |----------------|\r\n");
    
    /* Mostrar inicio */
    for (offset = 0; offset < show_head && offset < len; offset += 16) {
        line_len = len - offset;
        if (line_len > 16) line_len = 16;
        
        print_hex32(offset);
        xil_printf("  ");
        
        for (i = 0; i < 8; i++) {
            if (i < line_len) {
                print_hex_byte(buf[offset + i]);
                xil_printf(" ");
            } else {
                xil_printf("   ");
            }
        }
        xil_printf(" ");
        for (i = 8; i < 16; i++) {
            if (i < line_len) {
                print_hex_byte(buf[offset + i]);
                xil_printf(" ");
            } else {
                xil_printf("   ");
            }
        }
        xil_printf(" |");
        for (i = 0; i < 16; i++) {
            if (i < line_len) {
                print_ascii_char(buf[offset + i]);
            } else {
                xil_printf(" ");
            }
        }
        xil_printf("|\r\n");
    }
    
    /* Indicador de datos omitidos */
    xil_printf("...       ... %d bytes omitidos ...                        |................|\r\n",
               (int)(len - show_head - show_tail));
    
    /* Mostrar final */
    offset = len - show_tail;
    offset &= ~15U;  /* Alinear a 16 */
    
    for (; offset < len; offset += 16) {
        line_len = len - offset;
        if (line_len > 16) line_len = 16;
        
        print_hex32(offset);
        xil_printf("  ");
        
        for (i = 0; i < 8; i++) {
            if (i < line_len) {
                print_hex_byte(buf[offset + i]);
                xil_printf(" ");
            } else {
                xil_printf("   ");
            }
        }
        xil_printf(" ");
        for (i = 8; i < 16; i++) {
            if (i < line_len) {
                print_hex_byte(buf[offset + i]);
                xil_printf(" ");
            } else {
                xil_printf("   ");
            }
        }
        xil_printf(" |");
        for (i = 0; i < 16; i++) {
            if (i < line_len) {
                print_ascii_char(buf[offset + i]);
            } else {
                xil_printf(" ");
            }
        }
        xil_printf("|\r\n");
    }
    
    xil_printf("--------  -----------------------------------------------  |----------------|\r\n");
    xil_printf("Total: %d bytes (0x", (int)len);
    print_hex32(len);
    xil_printf(")\r\n\r\n");
}
#endif /* DESHABILITADO */

/*===========================================================================*/
/*                         CALLBACK DE ESCRITURA                             */
/*===========================================================================*/

/**
 * @brief Callback de escritura para la librería HDF5
 * 
 * Esta función es llamada por la librería cada vez que necesita
 * escribir datos. Almacena los datos en el buffer global.
 * 
 * En producción, podrías reemplazar esto con escritura directa
 * a SD card, QSPI flash, o transmisión por red.
 * 
 * @param buffer    Datos a escribir
 * @param size      Tamaño de los datos
 * @param offset    Posición donde escribir
 * @return          Bytes escritos, o -1 en error
 */
static int32_t hdf5_write_callback(const void* buffer, size_t size, uint64_t offset)
{
    uint32_t required_size;
    
    if (buffer == NULL || size == 0) {
        return 0;
    }
    
    /* Verificar que no excedemos el buffer */
    required_size = (uint32_t)offset + (uint32_t)size;
    
    if (required_size > HDF5_BUFFER_SIZE) {
        xil_printf("ERROR: Buffer overflow! offset=%d, size=%d, max=%d\r\n",
                   (int)offset, (int)size, HDF5_BUFFER_SIZE);
        return -1;
    }
    
    /* Copiar datos al buffer */
    hdf5_memcpy(g_hdf5_buffer + offset, buffer, size);
    
    /* Actualizar tamaño si es necesario */
    if (required_size > g_hdf5_size) {
        g_hdf5_size = required_size;
    }
    
    return (int32_t)size;
}

/*===========================================================================*/
/*                         FUNCIÓN PRINCIPAL                                 */
/*===========================================================================*/

/**
 * @brief Punto de entrada principal
 * 
 * Flujo:
 * 1. Inicializar archivo HDF5
 * 2. Crear grupo y datasets
 * 3. Escribir datos
 * 4. Cerrar archivo
 * 5. Mostrar hexdump del resultado
 */
int main(void)
{
    hdf5_file_t file;
    hdf5_status_t status;
    int32_t group_idx;
    int32_t temp_dset_idx;
    int32_t accel_dset_idx;
    int i;
    uint32_t j;  /* Para loops de diagnóstico */
    
    /* Datos de ejemplo - tamaños configurables */
    int32_t temp_data[TEST_TEMP_COUNT];
    float accel_data[TEST_ACCEL_COUNT];
    
    /*
     * =========================================
     * BANNER DE INICIO
     * =========================================
     */
    xil_printf("\r\n");
    xil_printf("============================================\r\n");
    xil_printf("  HDF5 Bare-Metal Writer para Zynq\r\n");
    xil_printf("  Version 1.0\r\n");
    xil_printf("============================================\r\n");
    xil_printf("\r\n");
    
    /*
     * =========================================
     * INICIALIZAR BUFFER
     * =========================================
     */
    xil_printf("[1/7] Inicializando buffer...\r\n");
    hdf5_memset(g_hdf5_buffer, 0, HDF5_BUFFER_SIZE);
    g_hdf5_size = 0;
    xil_printf("      Buffer: %d bytes disponibles\r\n", HDF5_BUFFER_SIZE);
    
    /*
     * =========================================
     * GENERAR DATOS DE PRUEBA
     * =========================================
     */
    xil_printf("[2/7] Generando datos de prueba...\r\n");
    xil_printf("      (Configuracion: TEST_TEMP_COUNT=%d, TEST_ACCEL_COUNT=%d)\r\n",
               TEST_TEMP_COUNT, TEST_ACCEL_COUNT);
    
    /* Temperaturas simuladas (20-29°C) */
    for (i = 0; i < TEST_TEMP_COUNT; i++) {
        temp_data[i] = 20 + (i % 10);
    }
    xil_printf("      temp_data: %d elementos x %d bytes = %d bytes total\r\n", 
               TEST_TEMP_COUNT, (int)sizeof(int32_t), (int)(TEST_TEMP_COUNT * sizeof(int32_t)));
    
    /* Aceleración simulada (m/s²) */
    for (i = 0; i < TEST_ACCEL_COUNT; i++) {
        accel_data[i] = (float)i * 1.5f;
    }
    xil_printf("      accel_data: %d elementos x %d bytes = %d bytes total\r\n",
               TEST_ACCEL_COUNT, (int)sizeof(float), (int)(TEST_ACCEL_COUNT * sizeof(float)));
    xil_printf("      TOTAL DATOS RAW ESPERADO: %d bytes\r\n", 
               (int)(TEST_TEMP_COUNT * sizeof(int32_t) + TEST_ACCEL_COUNT * sizeof(float)));
    
    /*
     * =========================================
     * INICIALIZAR ARCHIVO HDF5
     * =========================================
     */
    xil_printf("[3/7] Inicializando archivo HDF5...\r\n");
    
    status = hdf5_file_init(&file);
    if (status != HDF5_SUCCESS) {
        xil_printf("      ERROR: hdf5_file_init() retorno %d\r\n", (int)status);
        goto error_exit;
    }
    
    status = hdf5_file_set_write_callback(&file, hdf5_write_callback);
    if (status != HDF5_SUCCESS) {
        xil_printf("      ERROR: hdf5_file_set_write_callback() retorno %d\r\n", (int)status);
        goto error_exit;
    }
    xil_printf("      OK\r\n");
    
    /*
     * =========================================
     * CREAR GRUPO
     * =========================================
     */
    xil_printf("[4/7] Creando grupo /sensores...\r\n");
    
    group_idx = hdf5_file_create_group(&file, "/sensores");
    if (group_idx < 0) {
        xil_printf("      ERROR: hdf5_file_create_group() retorno %d\r\n", (int)group_idx);
        goto error_exit;
    }
    xil_printf("      OK (indice=%d)\r\n", (int)group_idx);
    
    /*
     * =========================================
     * CREAR DATASETS
     * =========================================
     */
    xil_printf("[5/7] Creando datasets...\r\n");
    
    /* Dataset de temperatura */
    temp_dset_idx = hdf5_file_create_dataset_int32(&file, group_idx, "temp", TEST_TEMP_COUNT);
    if (temp_dset_idx < 0) {
        xil_printf("      ERROR: crear dataset temp, codigo %d\r\n", (int)temp_dset_idx);
        goto error_exit;
    }
    xil_printf("      temp: %d x int32 (indice=%d)\r\n", TEST_TEMP_COUNT, (int)temp_dset_idx);
    
    /* Dataset de aceleración */
    accel_dset_idx = hdf5_file_create_dataset_float(&file, group_idx, "accel", TEST_ACCEL_COUNT);
    if (accel_dset_idx < 0) {
        xil_printf("      ERROR: crear dataset accel, codigo %d\r\n", (int)accel_dset_idx);
        goto error_exit;
    }
    xil_printf("      accel: %d x float (indice=%d)\r\n", TEST_ACCEL_COUNT, (int)accel_dset_idx);
    
    /*
     * =========================================
     * ESCRIBIR DATOS
     * =========================================
     */
    xil_printf("[6/7] Escribiendo datos...\r\n");
    
    status = hdf5_file_write_dataset(&file, temp_dset_idx, temp_data);
    if (status != HDF5_SUCCESS) {
        xil_printf("      ERROR: escribir temp, codigo %d\r\n", (int)status);
        goto error_exit;
    }
    xil_printf("      temp: OK (%d bytes)\r\n", (int)(TEST_TEMP_COUNT * sizeof(int32_t)));
    
    status = hdf5_file_write_dataset(&file, accel_dset_idx, accel_data);
    if (status != HDF5_SUCCESS) {
        xil_printf("      ERROR: escribir accel, codigo %d\r\n", (int)status);
        goto error_exit;
    }
    xil_printf("      accel: OK (%d bytes)\r\n", (int)(TEST_ACCEL_COUNT * sizeof(float)));
    
    /*
     * =========================================
     * CERRAR ARCHIVO
     * =========================================
     */
    xil_printf("[7/7] Cerrando archivo HDF5...\r\n");
    
    status = hdf5_file_close(&file);
    if (status != HDF5_SUCCESS) {
        xil_printf("      ERROR: hdf5_file_close() retorno %d\r\n", (int)status);
        goto error_exit;
    }
    xil_printf("      OK\r\n");
    
    /*
     * =========================================
     * RESULTADO
     * =========================================
     */
    xil_printf("\r\n");
    xil_printf("============================================\r\n");
    xil_printf("  ARCHIVO HDF5 CREADO EXITOSAMENTE\r\n");
    xil_printf("============================================\r\n");
    xil_printf("  g_hdf5_size (callback):     %d bytes\r\n", (int)g_hdf5_size);
    xil_printf("  hdf5_file_get_size():       %d bytes\r\n", (int)hdf5_file_get_size(&file));
    xil_printf("  file.io.current_offset:     %d bytes\r\n", (int)file.io.current_offset);
    xil_printf("  file.io.bytes_written:      %d bytes\r\n", (int)file.io.bytes_written);
    xil_printf("  file.superblock.eof_address: %d bytes\r\n", (int)file.superblock.eof_address);
    xil_printf("============================================\r\n");
    
    /* VERIFICAR DISCREPANCIA */
    if (g_hdf5_size != file.superblock.eof_address) {
        xil_printf("\r\n");
        xil_printf("!!! ALERTA: DISCREPANCIA DE TAMANIO !!!\r\n");
        xil_printf("  El tamanio del callback (%d) difiere del EOF (%d)\r\n",
                   (int)g_hdf5_size, (int)file.superblock.eof_address);
        xil_printf("  Usando EOF como tamanio real del archivo.\r\n");
        xil_printf("\r\n");
        /* Usar el valor correcto del superblock */
        g_hdf5_size = (uint32_t)file.superblock.eof_address;
    }
    
    /* Mostrar información de los datasets */
    xil_printf("\r\n");
    xil_printf(">>> INFORMACION DE DATASETS <<<\r\n");
    for (i = 0; i < (int)file.num_datasets; i++) {
        hdf5_dataset_t* ds = &file.datasets[i];
        xil_printf("  Dataset[%d]: '%s'\r\n", i, ds->name);
        xil_printf("    data_size:    %d bytes\r\n", (int)ds->data_size);
        xil_printf("    data_address: 0x%08X\r\n", (unsigned int)ds->data_address);
        xil_printf("    data_ready:   %s\r\n", ds->data_ready ? "SI" : "NO");
        xil_printf("    data_written: %s\r\n", ds->data_written ? "SI" : "NO");
        xil_printf("    header_written: %s\r\n", ds->header_written ? "SI" : "NO");
        xil_printf("    object_header: 0x%08X\r\n", 
                   (unsigned int)hdf5_dataset_get_object_header(ds));
    }
    
    xil_printf("\r\n");
    xil_printf(">>> INFORMACION DE GRUPOS <<<\r\n");
    xil_printf("  num_groups: %d\r\n", (int)file.num_groups);
    for (i = 0; i < (int)file.num_groups; i++) {
        hdf5_group_t* grp = &file.groups[i];
        xil_printf("  Group[%d]: '%s'\r\n", i, grp->name);
        xil_printf("    btree:  0x%08X\r\n", (unsigned int)hdf5_group_get_btree(grp));
        xil_printf("    heap:   0x%08X\r\n", (unsigned int)hdf5_group_get_heap(grp));
        xil_printf("    ohdr:   0x%08X\r\n", (unsigned int)hdf5_group_get_object_header(grp));
    }
    
    xil_printf("\r\n");
    xil_printf(">>> INFORMACION DEL ROOT GROUP <<<\r\n");
    xil_printf("  btree:  0x%08X\r\n", (unsigned int)hdf5_group_get_btree(&file.root_group));
    xil_printf("  heap:   0x%08X\r\n", (unsigned int)hdf5_group_get_heap(&file.root_group));
    xil_printf("  ohdr:   0x%08X\r\n", (unsigned int)hdf5_group_get_object_header(&file.root_group));
    xil_printf("============================================\r\n");
    
    /*
     * =========================================
     * HEXDUMP DEL ARCHIVO COMPLETO - SIN LÍMITES
     * =========================================
     * 
     * IMPRIME TODOS LOS BYTES DEL BUFFER SIN OMISIONES.
     * Desde offset 0x00000000 hasta el último byte.
     */
    xil_printf("\r\n");
    xil_printf(">>> HEXDUMP DEL ARCHIVO HDF5 - COMPLETO <<<\r\n");
    xil_printf("\r\n");
    
    /* ============================================================ */
    /* DIAGNÓSTICO EXHAUSTIVO - ANTES DEL HEXDUMP                   */
    /* ============================================================ */
    xil_printf("################################################################\r\n");
    xil_printf("#                 DIAGNOSTICO EXHAUSTIVO                       #\r\n");
    xil_printf("################################################################\r\n");
    xil_printf("\r\n");
    
    /* Información del buffer */
    xil_printf(">>> INFORMACION DEL BUFFER <<<\r\n");
    xil_printf("  g_hdf5_size (decimal):  %d\r\n", (int)g_hdf5_size);
    xil_printf("  g_hdf5_size (hex):      0x");
    print_hex32(g_hdf5_size);
    xil_printf("\r\n");
    xil_printf("  HDF5_BUFFER_SIZE:       %d (0x%X)\r\n", HDF5_BUFFER_SIZE, HDF5_BUFFER_SIZE);
    xil_printf("  Buffer base addr:       0x%08lX\r\n", (unsigned long)(size_t)g_hdf5_buffer);
    xil_printf("\r\n");
    
    /* Cálculos de verificación */
    xil_printf(">>> CALCULOS DE VERIFICACION <<<\r\n");
    xil_printf("  Ultimo byte offset:     0x");
    print_hex32(g_hdf5_size > 0 ? g_hdf5_size - 1 : 0);
    xil_printf(" (decimal: %d)\r\n", (int)(g_hdf5_size > 0 ? g_hdf5_size - 1 : 0));
    xil_printf("  Lineas totales:         %d\r\n", (int)((g_hdf5_size + 15) / 16));
    xil_printf("  Bytes ultima linea:     %d\r\n", (int)(g_hdf5_size % 16 == 0 ? 16 : g_hdf5_size % 16));
    xil_printf("  Offset ultima linea:    0x");
    print_hex32((g_hdf5_size / 16) * 16);
    xil_printf("\r\n");
    xil_printf("\r\n");
    
    /* Verificar bytes al final del buffer reportado */
    xil_printf(">>> VERIFICACION DE DATOS AL FINAL <<<\r\n");
    if (g_hdf5_size >= 16) {
        uint32_t check_offset = g_hdf5_size - 16;
        xil_printf("  Ultimos 16 bytes (offset 0x");
        print_hex32(check_offset);
        xil_printf("):\r\n");
        xil_printf("  ");
        for (j = 0; j < 16 && (check_offset + j) < g_hdf5_size; j++) {
            print_hex_byte(g_hdf5_buffer[check_offset + j]);
            xil_printf(" ");
        }
        xil_printf("\r\n");
    }
    xil_printf("\r\n");
    
    /* Verificar si hay datos DESPUÉS del tamaño reportado */
    xil_printf(">>> VERIFICACION DE DATOS POSTERIORES <<<\r\n");
    xil_printf("  (Buscando datos no-cero despues de g_hdf5_size)\r\n");
    {
        uint32_t extra_check = 256;  /* Verificar 256 bytes adicionales */
        uint32_t found_nonzero = 0;
        uint32_t first_nonzero_offset = 0;
        
        if (g_hdf5_size + extra_check <= HDF5_BUFFER_SIZE) {
            for (j = 0; j < extra_check; j++) {
                if (g_hdf5_buffer[g_hdf5_size + j] != 0) {
                    if (found_nonzero == 0) {
                        first_nonzero_offset = g_hdf5_size + j;
                    }
                    found_nonzero++;
                }
            }
        }
        
        if (found_nonzero > 0) {
            xil_printf("  ALERTA: Encontrados %d bytes no-cero despues de g_hdf5_size!\r\n", 
                       (int)found_nonzero);
            xil_printf("  Primer byte no-cero en offset: 0x");
            print_hex32(first_nonzero_offset);
            xil_printf("\r\n");
            xil_printf("  ESTO INDICA QUE g_hdf5_size NO SE ACTUALIZO CORRECTAMENTE!\r\n");
        } else {
            xil_printf("  OK: No hay datos adicionales despues de g_hdf5_size\r\n");
            xil_printf("  El archivo realmente tiene %d bytes\r\n", (int)g_hdf5_size);
        }
    }
    xil_printf("\r\n");
    
    /* Información del archivo HDF5 */
    xil_printf(">>> INFORMACION DEL ARCHIVO HDF5 <<<\r\n");
    xil_printf("  Tamanio reportado por hdf5_file_get_size(): %d bytes\r\n", 
               (int)hdf5_file_get_size(&file));
    xil_printf("\r\n");
    
    xil_printf("################################################################\r\n");
    xil_printf("#              INICIANDO HEXDUMP COMPLETO                      #\r\n");
    xil_printf("#  Rango: 0x00000000 - 0x");
    print_hex32(g_hdf5_size > 0 ? g_hdf5_size - 1 : 0);
    xil_printf("                         #\r\n");
    xil_printf("#  Total: %d bytes                                       ", (int)g_hdf5_size);
    if (g_hdf5_size < 1000) xil_printf("     ");
    else if (g_hdf5_size < 10000) xil_printf("    ");
    xil_printf("#\r\n");
    xil_printf("################################################################\r\n");
    xil_printf("\r\n");
    
    /* IMPRIMIR TODOS LOS BYTES - SIN CONDICIONES NI LÍMITES */
    print_hexdump(g_hdf5_buffer, g_hdf5_size);
    
    /* ============================================================ */
    /* DIAGNÓSTICO EXHAUSTIVO - DESPUÉS DEL HEXDUMP                 */
    /* ============================================================ */
    xil_printf("################################################################\r\n");
    xil_printf("#              HEXDUMP COMPLETADO                              #\r\n");
    xil_printf("################################################################\r\n");
    xil_printf("  Bytes solicitados:  %d\r\n", (int)g_hdf5_size);
    xil_printf("  Estado: Funcion print_hexdump() retorno normalmente\r\n");
    xil_printf("################################################################\r\n");
    
    /*
     * =========================================
     * VERIFICACIÓN DE SIGNATURE HDF5
     * =========================================
     */
    xil_printf(">>> VERIFICACION DE SIGNATURE HDF5 <<<\r\n");
    xil_printf("Primeros 8 bytes: ");
    for (i = 0; i < 8; i++) {
        print_hex_byte(g_hdf5_buffer[i]);
        xil_printf(" ");
    }
    xil_printf("\r\n");
    xil_printf("Esperado:         89 48 44 46 0D 0A 1A 0A\r\n");
    
    if (g_hdf5_buffer[0] == 0x89 &&
        g_hdf5_buffer[1] == 'H' &&
        g_hdf5_buffer[2] == 'D' &&
        g_hdf5_buffer[3] == 'F' &&
        g_hdf5_buffer[4] == 0x0D &&
        g_hdf5_buffer[5] == 0x0A &&
        g_hdf5_buffer[6] == 0x1A &&
        g_hdf5_buffer[7] == 0x0A) {
        xil_printf("Resultado:        VALIDO (signature HDF5 correcto)\r\n");
    } else {
        xil_printf("Resultado:        INVALIDO (signature incorrecto)\r\n");
    }
    
    xil_printf("\r\n");
    xil_printf("============================================\r\n");
    xil_printf("  FIN DEL PROGRAMA\r\n");
    xil_printf("============================================\r\n");
    xil_printf("\r\n");
    
    /*
     * En este punto, g_hdf5_buffer contiene el archivo HDF5 completo.
     * Puedes:
     * - Escribirlo a SD card con FatFS
     * - Enviarlo por Ethernet
     * - Guardarlo en QSPI flash
     * - Transferirlo por UART (más lento)
     */
    
#ifdef PLATFORM_PC_STDIO
    /* En PC: guardar archivo a disco para verificación */
    {
        FILE* fp = fopen("output_test.h5", "wb");
        if (fp != NULL) {
            size_t written = fwrite(g_hdf5_buffer, 1, g_hdf5_size, fp);
            fclose(fp);
            xil_printf("\r\n");
            xil_printf(">>> ARCHIVO GUARDADO EN DISCO <<<\r\n");
            xil_printf("  Nombre: output_test.h5\r\n");
            xil_printf("  Bytes escritos: %d de %d\r\n", (int)written, (int)g_hdf5_size);
            xil_printf("  Verificar con: h5dump output_test.h5\r\n");
            xil_printf("\r\n");
        }
    }
    
    /* En PC: terminar el programa normalmente */
    xil_printf(">>> PROGRAMA TERMINADO (modo PC) <<<\r\n");
    return 0;
#else
    /* Loop infinito (típico en bare-metal) */
    while (1) {
        /* Idle */
    }
    
    return 0;
#endif

error_exit:
    xil_printf("\r\n");
    xil_printf("!!! ERROR: El programa termino con errores !!!\r\n");
    xil_printf("\r\n");
    
    while (1) {
        /* Error loop */
    }
    
    return -1;
}

/*===========================================================================*/
/*                         FIN DEL ARCHIVO                                   */
/*===========================================================================*/