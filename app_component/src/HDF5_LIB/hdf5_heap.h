/**
 * @file hdf5_heap.h
 * @brief Manejo del Local Heap HDF5
 * 
 * El Local Heap es una estructura que almacena strings cortos,
 * principalmente nombres de links/objetos dentro de un grupo.
 * 
 * Cada grupo tiene su propio local heap asociado. Los nombres
 * de los objetos se almacenan aquí y se referencian por offset.
 * 
 * Estructura del Local Heap:
 * 1. Header ("HEAP", version, tamaño, free list, dirección de datos)
 * 2. Data segment (donde se almacenan los strings)
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_HEAP_H
#define HDF5_HEAP_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"
#include "../HDF5_STRUC/hdf5_master_structs.h"
#include "hdf5_io.h"

/*===========================================================================*/
/*                         CONFIGURACIÓN                                     */
/*===========================================================================*/

/**
 * @brief Máximo número de strings en un heap
 */
#define HDF5_HEAP_MAX_STRINGS       128

/**
 * @brief Tamaño inicial del heap data
 */
#define HDF5_HEAP_INITIAL_SIZE      256

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Entrada de string en el heap
 */
typedef struct {
    uint64_t    offset;         /* Offset en el data segment */
    uint16_t    length;         /* Longitud incluyendo null terminator */
    hdf5_bool_t used;           /* Está en uso? */
} hdf5_heap_string_t;

/**
 * @brief Estado del Local Heap
 * 
 * Mantiene información sobre el heap durante la construcción.
 */
typedef struct {
    uint64_t            header_address;     /* Dirección del header */
    uint64_t            data_address;       /* Dirección del data segment */
    uint64_t            data_size;          /* Tamaño total del data segment */
    uint64_t            used_size;          /* Bytes usados en data segment */
    uint64_t            free_list_offset;   /* Offset del free list head */
    
    /* Buffer de datos del heap */
    uint8_t*            data_buffer;        /* Buffer para los datos */
    size_t              buffer_capacity;    /* Capacidad del buffer */
    
    /* Tracking de strings */
    hdf5_heap_string_t  strings[HDF5_HEAP_MAX_STRINGS];
    uint16_t            num_strings;        /* Número de strings */
    
    hdf5_bool_t         written;            /* Ya se escribió? */
} hdf5_heap_state_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Inicializa un local heap
 * 
 * @param heap          Puntero al estado del heap
 * @param data_buffer   Buffer para almacenar los datos del heap
 * @param buffer_size   Tamaño del buffer
 * @return              HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_heap_init(hdf5_heap_state_t* heap,
                              uint8_t* data_buffer,
                              size_t buffer_size);

/**
 * @brief Agrega un string al heap
 * 
 * @param heap      Estado del heap
 * @param str       String a agregar (null-terminated)
 * @param offset    [out] Offset donde se almacenó el string
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_heap_add_string(hdf5_heap_state_t* heap,
                                    const char* str,
                                    uint64_t* offset);

/**
 * @brief Reserva el string vacío al inicio del heap
 * 
 * El string vacío (solo null terminator) en offset 0 es usado
 * por el root group symbol table entry.
 * 
 * @param heap      Estado del heap
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_heap_reserve_empty_string(hdf5_heap_state_t* heap);

/**
 * @brief Obtiene el tamaño del header del heap
 * 
 * @return      Tamaño en bytes
 */
size_t hdf5_heap_header_size(void);

/**
 * @brief Obtiene el tamaño total del data segment
 * 
 * @param heap      Estado del heap
 * @return          Tamaño alineado a 8 bytes
 */
size_t hdf5_heap_data_size(const hdf5_heap_state_t* heap);

/**
 * @brief Escribe el local heap al archivo
 * 
 * Escribe tanto el header como el data segment.
 * 
 * @param heap      Estado del heap
 * @param io        Contexto de I/O
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_heap_write(hdf5_heap_state_t* heap,
                               hdf5_io_context_t* io);

/**
 * @brief Obtiene la dirección del header del heap
 * 
 * Solo válido después de llamar hdf5_heap_write().
 * 
 * @param heap      Estado del heap
 * @return          Dirección del header
 */
uint64_t hdf5_heap_get_address(const hdf5_heap_state_t* heap);

/**
 * @brief Busca un string en el heap y devuelve su offset
 * 
 * @param heap      Estado del heap
 * @param str       String a buscar
 * @param offset    [out] Offset si se encontró
 * @return          HDF5_SUCCESS si se encontró, HDF5_ERR_NOT_FOUND si no
 */
hdf5_status_t hdf5_heap_find_string(const hdf5_heap_state_t* heap,
                                     const char* str,
                                     uint64_t* offset);

#endif /* HDF5_HEAP_H */