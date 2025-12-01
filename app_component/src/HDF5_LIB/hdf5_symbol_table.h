/**
 * @file hdf5_symbol_table.h
 * @brief Manejo de Symbol Tables HDF5
 * 
 * Las Symbol Tables almacenan las entries de un grupo (los links
 * a objetos hijos). Cada entry contiene:
 * - Offset del nombre en el local heap
 * - Dirección del object header del objeto
 * - Información de cache (para grupos: B-tree y heap addresses)
 * 
 * Los Symbol Table Nodes son accedidos a través del B-tree del grupo.
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_SYMBOL_TABLE_H
#define HDF5_SYMBOL_TABLE_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"
#include "../HDF5_STRUC/hdf5_master_structs.h"
#include "hdf5_io.h"

/*===========================================================================*/
/*                         CONFIGURACIÓN                                     */
/*===========================================================================*/

/**
 * @brief Máximo número de entries en un Symbol Table Node
 */
#define HDF5_SNOD_MAX_ENTRIES       32

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Entry de Symbol Table
 */
typedef struct {
    uint64_t    name_offset;        /* Offset del nombre en local heap */
    uint64_t    object_header;      /* Dirección del object header */
    uint32_t    cache_type;         /* 0=none, 1=group, 2=slink */
    
    /* Cache para grupos (cache_type == 1) */
    uint64_t    cached_btree;       /* B-tree del grupo hijo */
    uint64_t    cached_heap;        /* Local heap del grupo hijo */
    
    hdf5_bool_t used;               /* Entry en uso? */
} hdf5_symtab_entry_t;

/**
 * @brief Estado del Symbol Table Node
 */
typedef struct {
    uint64_t            address;            /* Dirección del node */
    uint16_t            num_entries;        /* Número de entries */
    hdf5_symtab_entry_t entries[HDF5_SNOD_MAX_ENTRIES];
    hdf5_bool_t         written;            /* Ya se escribió? */
} hdf5_symtab_node_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Inicializa un Symbol Table Node
 * 
 * @param node      Puntero al node
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_symtab_node_init(hdf5_symtab_node_t* node);

/**
 * @brief Agrega una entry para un dataset
 * 
 * @param node          Node
 * @param name_offset   Offset del nombre en local heap
 * @param object_header Dirección del object header
 * @return              HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_symtab_add_dataset(hdf5_symtab_node_t* node,
                                       uint64_t name_offset,
                                       uint64_t object_header);

/**
 * @brief Agrega una entry para un grupo
 * 
 * @param node          Node
 * @param name_offset   Offset del nombre en local heap
 * @param object_header Dirección del object header del grupo
 * @param btree_addr    Dirección del B-tree del grupo
 * @param heap_addr     Dirección del local heap del grupo
 * @return              HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_symtab_add_group(hdf5_symtab_node_t* node,
                                     uint64_t name_offset,
                                     uint64_t object_header,
                                     uint64_t btree_addr,
                                     uint64_t heap_addr);

/**
 * @brief Obtiene el tamaño de un Symbol Table Node
 * 
 * @param num_entries   Número de entries
 * @return              Tamaño en bytes
 */
size_t hdf5_symtab_node_size(uint16_t num_entries);

/**
 * @brief Obtiene el tamaño de una Symbol Table Entry
 * 
 * @return              Tamaño en bytes (con offsets de 8 bytes)
 */
size_t hdf5_symtab_entry_size(void);

/**
 * @brief Escribe un Symbol Table Node al archivo
 * 
 * @param node      Node a escribir
 * @param io        Contexto de I/O
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_symtab_node_write(hdf5_symtab_node_t* node,
                                      hdf5_io_context_t* io);

/**
 * @brief Obtiene la dirección del node
 * 
 * @param node      Node
 * @return          Dirección
 */
uint64_t hdf5_symtab_node_get_address(const hdf5_symtab_node_t* node);

#endif /* HDF5_SYMBOL_TABLE_H */