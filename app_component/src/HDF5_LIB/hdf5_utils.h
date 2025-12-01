/**
 * @file hdf5_utils.h
 * @brief Funciones de utilidad para HDF5 bare-metal
 * 
 * Incluye funciones para manejo de strings, cálculos de checksum,
 * y otras operaciones auxiliares.
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_UTILS_H
#define HDF5_UTILS_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"

/*===========================================================================*/
/*                         FUNCIONES DE STRING                               */
/*===========================================================================*/

/**
 * @brief Calcula la longitud de un string (sin contar null terminator)
 * 
 * @param str       String a medir
 * @return          Longitud del string
 */
size_t hdf5_strlen(const char* str);

/**
 * @brief Copia un string
 * 
 * @param dest      Buffer destino
 * @param src       String fuente
 * @param max_len   Tamaño máximo del buffer destino
 * @return          Puntero a dest
 */
char* hdf5_strncpy(char* dest, const char* src, size_t max_len);

/**
 * @brief Compara dos strings
 * 
 * @param s1        Primer string
 * @param s2        Segundo string
 * @return          0 si son iguales, <0 si s1<s2, >0 si s1>s2
 */
int hdf5_strcmp(const char* s1, const char* s2);

/**
 * @brief Compara hasta n caracteres de dos strings
 */
int hdf5_strncmp(const char* s1, const char* s2, size_t n);

/*===========================================================================*/
/*                         FUNCIONES DE MEMORIA                              */
/*===========================================================================*/

/**
 * @brief Copia memoria
 * 
 * @param dest      Destino
 * @param src       Fuente
 * @param n         Número de bytes
 * @return          Puntero a dest
 */
void* hdf5_memcpy(void* dest, const void* src, size_t n);

/**
 * @brief Establece memoria a un valor
 * 
 * @param dest      Destino
 * @param c         Valor a establecer
 * @param n         Número de bytes
 * @return          Puntero a dest
 */
void* hdf5_memset(void* dest, int c, size_t n);

/**
 * @brief Compara memoria
 * 
 * @param s1        Primer buffer
 * @param s2        Segundo buffer
 * @param n         Número de bytes a comparar
 * @return          0 si son iguales
 */
int hdf5_memcmp(const void* s1, const void* s2, size_t n);

/*===========================================================================*/
/*                         CHECKSUM                                          */
/*===========================================================================*/

/**
 * @brief Calcula checksum de metadata (lookup3 de Jenkins)
 * 
 * HDF5 usa el algoritmo lookup3 de Bob Jenkins para checksums
 * de estructuras de metadatos (versión 2+).
 * 
 * @param data      Datos a calcular
 * @param length    Longitud en bytes
 * @param initval   Valor inicial (generalmente 0)
 * @return          Checksum de 32 bits
 */
uint32_t hdf5_checksum(const void* data, size_t length, uint32_t initval);

/**
 * @brief Actualiza un checksum existente con más datos
 * 
 * @param current   Checksum actual
 * @param data      Nuevos datos
 * @param length    Longitud de nuevos datos
 * @return          Checksum actualizado
 */
uint32_t hdf5_checksum_update(uint32_t current, const void* data, size_t length);

/*===========================================================================*/
/*                         CONVERSIÓN DE BYTES                               */
/*===========================================================================*/

/**
 * @brief Lee un uint16_t little-endian desde un buffer
 */
uint16_t hdf5_read_u16_le(const uint8_t* buffer);

/**
 * @brief Lee un uint32_t little-endian desde un buffer
 */
uint32_t hdf5_read_u32_le(const uint8_t* buffer);

/**
 * @brief Lee un uint64_t little-endian desde un buffer
 */
uint64_t hdf5_read_u64_le(const uint8_t* buffer);

/**
 * @brief Escribe un uint16_t little-endian a un buffer
 */
void hdf5_write_u16_le(uint8_t* buffer, uint16_t value);

/**
 * @brief Escribe un uint32_t little-endian a un buffer
 */
void hdf5_write_u32_le(uint8_t* buffer, uint32_t value);

/**
 * @brief Escribe un uint64_t little-endian a un buffer
 */
void hdf5_write_u64_le(uint8_t* buffer, uint64_t value);

/*===========================================================================*/
/*                         CÁLCULOS DE TAMAÑO                                */
/*===========================================================================*/

/**
 * @brief Calcula el tamaño de un Symbol Table Entry
 * 
 * @param sizeof_offset     Tamaño de offsets en bytes
 * @return                  Tamaño en bytes
 */
size_t hdf5_symbol_table_entry_size(uint8_t sizeof_offset);

/**
 * @brief Calcula el tamaño mínimo de un Object Header v1
 * 
 * @return                  Tamaño mínimo en bytes
 */
size_t hdf5_object_header_v1_min_size(void);

/**
 * @brief Calcula el número total de elementos de un dataspace
 * 
 * @param rank      Número de dimensiones
 * @param dims      Array de dimensiones
 * @return          Número total de elementos
 */
uint64_t hdf5_dataspace_num_elements(uint8_t rank, const uint64_t* dims);

/*===========================================================================*/
/*                         VALIDACIÓN                                        */
/*===========================================================================*/

/**
 * @brief Verifica si un offset es válido (no es UNDEFINED)
 */
hdf5_bool_t hdf5_addr_valid(uint64_t addr);

/**
 * @brief Verifica si una longitud es válida (no es UNDEFINED)
 */
hdf5_bool_t hdf5_size_valid(uint64_t size);

/*===========================================================================*/
/*                         DEBUG (opcional)                                  */
/*===========================================================================*/

#ifdef HDF5_DEBUG
/**
 * @brief Imprime información de debug
 * 
 * Esta función usa xil_printf si está disponible.
 */
void hdf5_debug_print(const char* format, ...);
#else
#define hdf5_debug_print(...) ((void)0)
#endif

#endif /* HDF5_UTILS_H */