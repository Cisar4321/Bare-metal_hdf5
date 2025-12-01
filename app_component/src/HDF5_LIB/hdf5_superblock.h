/**
 * @file hdf5_superblock.h
 * @brief Manejo del Superblock HDF5
 * 
 * El Superblock es la primera estructura en un archivo HDF5.
 * Contiene información esencial sobre el formato del archivo
 * y apunta al grupo raíz.
 * 
 * Esta implementación usa Superblock versión 0, que es la
 * más compatible con todos los lectores HDF5.
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_SUPERBLOCK_H
#define HDF5_SUPERBLOCK_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"
#include "../HDF5_STRUC/hdf5_master_structs.h"
#include "hdf5_io.h"

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Configuración del superblock
 * 
 * Parámetros configurables para el superblock.
 */
typedef struct {
    uint16_t    group_leaf_k;           /* K value for group leaf nodes */
    uint16_t    group_internal_k;       /* K value for group internal nodes */
    uint8_t     sizeof_offset;          /* Size of offsets (4 or 8) */
    uint8_t     sizeof_length;          /* Size of lengths (4 or 8) */
    uint64_t    base_address;           /* Base address (usually 0) */
} hdf5_superblock_config_t;

/**
 * @brief Estado del superblock
 * 
 * Mantiene la información del superblock durante la creación del archivo.
 */
typedef struct {
    hdf5_superblock_config_t config;
    uint64_t    superblock_address;     /* Where superblock was written */
    uint64_t    eof_address;            /* End of file (updated) */
    uint64_t    root_group_btree;       /* Root group B-tree address */
    uint64_t    root_group_heap;        /* Root group local heap address */
    uint64_t    root_group_object;      /* Root group object header */
    hdf5_bool_t written;                /* Has superblock been written? */
} hdf5_superblock_state_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Inicializa la configuración del superblock con valores por defecto
 * 
 * @param config    Puntero a la configuración
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_superblock_config_init(hdf5_superblock_config_t* config);

/**
 * @brief Inicializa el estado del superblock
 * 
 * @param state     Puntero al estado
 * @param config    Configuración a usar
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_superblock_init(hdf5_superblock_state_t* state, 
                                    const hdf5_superblock_config_t* config);

/**
 * @brief Escribe el superblock al archivo
 * 
 * Esta función escribe el superblock inicial. Debe llamarse
 * después de que las estructuras del root group estén creadas.
 * 
 * @param state     Estado del superblock
 * @param io        Contexto de I/O
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_superblock_write(hdf5_superblock_state_t* state,
                                     hdf5_io_context_t* io);

/**
 * @brief Actualiza el EOF address en el superblock
 * 
 * Esta función debe llamarse al cerrar el archivo para
 * actualizar la dirección de fin de archivo.
 * 
 * @param state     Estado del superblock
 * @param io        Contexto de I/O
 * @param eof       Nueva dirección de fin de archivo
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_superblock_update_eof(hdf5_superblock_state_t* state,
                                          hdf5_io_context_t* io,
                                          uint64_t eof);

/**
 * @brief Establece las direcciones del root group
 * 
 * @param state         Estado del superblock
 * @param btree_addr    Dirección del B-tree del root group
 * @param heap_addr     Dirección del local heap del root group
 * @return              HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_superblock_set_root_group(hdf5_superblock_state_t* state,
                                              uint64_t btree_addr,
                                              uint64_t heap_addr,
                                              uint64_t object_header_addr) ;

/**
 * @brief Obtiene el tamaño del superblock versión 0
 * 
 * @param sizeof_offset     Tamaño de offsets
 * @return                  Tamaño total del superblock
 */
size_t hdf5_superblock_v0_size(uint8_t sizeof_offset);

/**
 * @brief Escribe la signature HDF5
 * 
 * Función de utilidad para escribir solo la signature.
 * 
 * @param io        Contexto de I/O
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_write_signature(hdf5_io_context_t* io);

#endif /* HDF5_SUPERBLOCK_H */