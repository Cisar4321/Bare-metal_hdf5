/**
 * @file hdf5_utils.c
 * @brief Implementación de funciones de utilidad
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_utils.h"

/*===========================================================================*/
/*                         FUNCIONES DE STRING                               */
/*===========================================================================*/

size_t hdf5_strlen(const char* str)
{
    const char* s = str;
    if (s == NULL) {
        return 0;
    }
    while (*s) {
        s++;
    }
    return (size_t)(s - str);
}

char* hdf5_strncpy(char* dest, const char* src, size_t max_len)
{
    size_t i;
    
    if (dest == NULL || src == NULL || max_len == 0) {
        return dest;
    }
    
    for (i = 0; i < max_len - 1 && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    dest[i] = '\0';
    
    return dest;
}

int hdf5_strcmp(const char* s1, const char* s2)
{
    if (s1 == NULL && s2 == NULL) return 0;
    if (s1 == NULL) return -1;
    if (s2 == NULL) return 1;
    
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

int hdf5_strncmp(const char* s1, const char* s2, size_t n)
{
    if (n == 0) return 0;
    if (s1 == NULL && s2 == NULL) return 0;
    if (s1 == NULL) return -1;
    if (s2 == NULL) return 1;
    
    while (n > 0 && *s1 && (*s1 == *s2)) {
        s1++;
        s2++;
        n--;
    }
    if (n == 0) return 0;
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

/*===========================================================================*/
/*                         FUNCIONES DE MEMORIA                              */
/*===========================================================================*/

void* hdf5_memcpy(void* dest, const void* src, size_t n)
{
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;
    
    if (dest == NULL || src == NULL) {
        return dest;
    }
    
    while (n > 0) {
        *d++ = *s++;
        n--;
    }
    
    return dest;
}


void* hdf5_memset(void* dest, int c, size_t n)
{
    uint8_t* d = (uint8_t*)dest;
    
    if (dest == NULL) {
        return dest;
    }
    
    // Versión corregida
    for (size_t i = 0; i < n; i++) {
        d[i] = (uint8_t)c;
    }
    
    return dest;
}

int hdf5_memcmp(const void* s1, const void* s2, size_t n)
{
    const uint8_t* p1 = (const uint8_t*)s1;
    const uint8_t* p2 = (const uint8_t*)s2;
    
    if (s1 == NULL && s2 == NULL) return 0;
    if (s1 == NULL) return -1;
    if (s2 == NULL) return 1;
    
    while (n > 0) {
        if (*p1 != *p2) {
            return *p1 - *p2;
        }
        p1++;
        p2++;
        n--;
    }
    
    return 0;
}

/*===========================================================================*/
/*                         CHECKSUM (Lookup3 de Jenkins)                     */
/*===========================================================================*/

/**
 * Implementación del algoritmo lookup3 de Bob Jenkins.
 * Este es el checksum usado por HDF5 para estructuras de metadatos.
 */

#define rot(x,k) (((x)<<(k)) | ((x)>>(32-(k))))

#define mix(a,b,c) \
{ \
    a -= c;  a ^= rot(c, 4);  c += b; \
    b -= a;  b ^= rot(a, 6);  a += c; \
    c -= b;  c ^= rot(b, 8);  b += a; \
    a -= c;  a ^= rot(c,16);  c += b; \
    b -= a;  b ^= rot(a,19);  a += c; \
    c -= b;  c ^= rot(b, 4);  b += a; \
}

#define final(a,b,c) \
{ \
    c ^= b; c -= rot(b,14); \
    a ^= c; a -= rot(c,11); \
    b ^= a; b -= rot(a,25); \
    c ^= b; c -= rot(b,16); \
    a ^= c; a -= rot(c,4);  \
    b ^= a; b -= rot(a,14); \
    c ^= b; c -= rot(b,24); \
}

uint32_t hdf5_checksum(const void* data, size_t length, uint32_t initval)
{
    uint32_t a, b, c;
    const uint8_t* k = (const uint8_t*)data;
    
    /* Set up the internal state */
    a = b = c = 0xdeadbeef + ((uint32_t)length) + initval;
    
    /* Handle most of the key */
    while (length > 12) {
        a += k[0];
        a += ((uint32_t)k[1]) << 8;
        a += ((uint32_t)k[2]) << 16;
        a += ((uint32_t)k[3]) << 24;
        b += k[4];
        b += ((uint32_t)k[5]) << 8;
        b += ((uint32_t)k[6]) << 16;
        b += ((uint32_t)k[7]) << 24;
        c += k[8];
        c += ((uint32_t)k[9]) << 8;
        c += ((uint32_t)k[10]) << 16;
        c += ((uint32_t)k[11]) << 24;
        mix(a, b, c);
        length -= 12;
        k += 12;
    }
    
    /* Handle the last 11 bytes */
    switch (length) {
        case 12: c += ((uint32_t)k[11]) << 24; /* fall through */
        case 11: c += ((uint32_t)k[10]) << 16; /* fall through */
        case 10: c += ((uint32_t)k[9]) << 8;   /* fall through */
        case 9:  c += k[8];                     /* fall through */
        case 8:  b += ((uint32_t)k[7]) << 24;  /* fall through */
        case 7:  b += ((uint32_t)k[6]) << 16;  /* fall through */
        case 6:  b += ((uint32_t)k[5]) << 8;   /* fall through */
        case 5:  b += k[4];                     /* fall through */
        case 4:  a += ((uint32_t)k[3]) << 24;  /* fall through */
        case 3:  a += ((uint32_t)k[2]) << 16;  /* fall through */
        case 2:  a += ((uint32_t)k[1]) << 8;   /* fall through */
        case 1:  a += k[0];
                 final(a, b, c);
                 break;
        case 0:
        default:
                 break;
    }
    
    return c;
}

uint32_t hdf5_checksum_update(uint32_t current, const void* data, size_t length)
{
    /* Para una implementación simple, recalculamos */
    /* Una implementación más eficiente mantendría el estado interno */
    return hdf5_checksum(data, length, current);
}

/*===========================================================================*/
/*                         CONVERSIÓN DE BYTES                               */
/*===========================================================================*/

uint16_t hdf5_read_u16_le(const uint8_t* buffer)
{
    return (uint16_t)buffer[0] |
           ((uint16_t)buffer[1] << 8);
}

uint32_t hdf5_read_u32_le(const uint8_t* buffer)
{
    return (uint32_t)buffer[0] |
           ((uint32_t)buffer[1] << 8) |
           ((uint32_t)buffer[2] << 16) |
           ((uint32_t)buffer[3] << 24);
}

uint64_t hdf5_read_u64_le(const uint8_t* buffer)
{
    return (uint64_t)buffer[0] |
           ((uint64_t)buffer[1] << 8) |
           ((uint64_t)buffer[2] << 16) |
           ((uint64_t)buffer[3] << 24) |
           ((uint64_t)buffer[4] << 32) |
           ((uint64_t)buffer[5] << 40) |
           ((uint64_t)buffer[6] << 48) |
           ((uint64_t)buffer[7] << 56);
}

void hdf5_write_u16_le(uint8_t* buffer, uint16_t value)
{
    buffer[0] = (uint8_t)(value & 0xFF);
    buffer[1] = (uint8_t)((value >> 8) & 0xFF);
}

void hdf5_write_u32_le(uint8_t* buffer, uint32_t value)
{
    buffer[0] = (uint8_t)(value & 0xFF);
    buffer[1] = (uint8_t)((value >> 8) & 0xFF);
    buffer[2] = (uint8_t)((value >> 16) & 0xFF);
    buffer[3] = (uint8_t)((value >> 24) & 0xFF);
}

void hdf5_write_u64_le(uint8_t* buffer, uint64_t value)
{
    buffer[0] = (uint8_t)(value & 0xFF);
    buffer[1] = (uint8_t)((value >> 8) & 0xFF);
    buffer[2] = (uint8_t)((value >> 16) & 0xFF);
    buffer[3] = (uint8_t)((value >> 24) & 0xFF);
    buffer[4] = (uint8_t)((value >> 32) & 0xFF);
    buffer[5] = (uint8_t)((value >> 40) & 0xFF);
    buffer[6] = (uint8_t)((value >> 48) & 0xFF);
    buffer[7] = (uint8_t)((value >> 56) & 0xFF);
}

/*===========================================================================*/
/*                         CÁLCULOS DE TAMAÑO                                */
/*===========================================================================*/

size_t hdf5_symbol_table_entry_size(uint8_t sizeof_offset)
{
    /* 
     * Symbol Table Entry:
     * - Link name offset: sizeof_offset
     * - Object header address: sizeof_offset
     * - Cache type: 4 bytes
     * - Reserved: 4 bytes
     * - Scratch pad: 16 bytes
     */
    return (size_t)(sizeof_offset * 2) + 4 + 4 + 16;
}

size_t hdf5_object_header_v1_min_size(void)
{
    /*
     * Object Header v1 prefix:
     * - Version: 1 byte
     * - Reserved: 1 byte
     * - Number of messages: 2 bytes
     * - Reference count: 4 bytes
     * - Header size: 4 bytes
     * Total: 12 bytes
     */
    return 12;
}

uint64_t hdf5_dataspace_num_elements(uint8_t rank, const uint64_t* dims)
{
    uint64_t total = 1;
    uint8_t i;
    
    if (rank == 0) {
        /* Scalar */
        return 1;
    }
    
    if (dims == NULL) {
        return 0;
    }
    
    for (i = 0; i < rank; i++) {
        if (dims[i] == HDF5_UNLIMITED) {
            /* Cannot compute size for unlimited dimension */
            return 0;
        }
        total *= dims[i];
    }
    
    return total;
}

/*===========================================================================*/
/*                         VALIDACIÓN                                        */
/*===========================================================================*/

hdf5_bool_t hdf5_addr_valid(uint64_t addr)
{
    return (addr != HDF5_UNDEFINED_ADDR) ? HDF5_TRUE : HDF5_FALSE;
}

hdf5_bool_t hdf5_size_valid(uint64_t size)
{
    return (size != HDF5_UNDEFINED_SIZE) ? HDF5_TRUE : HDF5_FALSE;
}

/*===========================================================================*/
/*                         DEBUG                                             */
/*===========================================================================*/

#ifdef HDF5_DEBUG
#include "xil_printf.h"
#include <stdarg.h>

void hdf5_debug_print(const char* format, ...)
{
    /* Implementación básica usando xil_printf */
    /* Nota: xil_printf no soporta todos los formatos de printf estándar */
    va_list args;
    va_start(args, format);
    /* xil_printf no tiene vxil_printf, así que hacemos algo simple */
    xil_printf("%s", format);
    va_end(args);
}
#endif