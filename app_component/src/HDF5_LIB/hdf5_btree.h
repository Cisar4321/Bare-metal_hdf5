/**
 * @file hdf5_btree.h
 * @brief Manejo de B-tree versión 1 para HDF5
 * 
 * Los B-trees en HDF5 se usan para:
 * - Type 0: Indexar nombres de objetos en grupos (symbol tables)
 * - Type 1: Indexar chunks en datasets chunked
 * 
 * Esta implementación soporta B-trees tipo 0 para grupos.
 * 
 * Estructura del B-tree:
 * - Node header ("TREE", tipo, nivel, entries usadas, siblings)
 * - Keys y child pointers (para nodos internos)
 * - Keys y symbol table node addresses (para hojas)
 * 
 * Para grupos pequeños, usamos un B-tree degenerado con un solo
 * nodo hoja que apunta directamente a un Symbol Table Node.
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_BTREE_H
#define HDF5_BTREE_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"
#include "../HDF5_STRUC/hdf5_master_structs.h"
#include "hdf5_io.h"

/*===========================================================================*/
/*                         CONFIGURACIÓN                                     */
/*===========================================================================*/

/**
 * @brief Máximo número de entries en un nodo B-tree
 * 
 * Para type 0 (grupos), el máximo es 2*K donde K es el group_leaf_k.
 * Usamos K=4 por defecto, lo que da máximo 8 entries.
 */
#define HDF5_BTREE_MAX_ENTRIES          16

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Entry en un B-tree tipo 0 (grupo)
 * 
 * Cada entry tiene una key (offset del nombre en el local heap)
 * y un child pointer (dirección del symbol table node o subtree).
 */
typedef struct {
    uint64_t    key;            /* Offset del nombre en local heap */
    uint64_t    child;          /* Dirección del child node */
} hdf5_btree_entry_t;

/**
 * @brief Estado del B-tree
 */
typedef struct {
    uint64_t            address;        /* Dirección del nodo raíz */
    uint8_t             node_type;      /* 0=grupo, 1=chunked */
    uint8_t             node_level;     /* 0=hoja, >0=interno */
    uint16_t            entries_used;   /* Número de entries */
    uint64_t            left_sibling;   /* Sibling izquierdo (o UNDEFINED) */
    uint64_t            right_sibling;  /* Sibling derecho (o UNDEFINED) */
    
    /* Entries del nodo */
    hdf5_btree_entry_t  entries[HDF5_BTREE_MAX_ENTRIES];
    
    /* La key final (una más que entries) */
    uint64_t            final_key;
    
    hdf5_bool_t         written;        /* Ya se escribió? */
} hdf5_btree_state_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Inicializa un B-tree para grupos
 * 
 * @param btree     Puntero al estado del B-tree
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_btree_init_group(hdf5_btree_state_t* btree);

/**
 * @brief Agrega una entry al B-tree
 * 
 * @param btree         Estado del B-tree
 * @param key           Key (offset del nombre en heap)
 * @param child_addr    Dirección del child
 * @return              HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_btree_add_entry(hdf5_btree_state_t* btree,
                                    uint64_t key,
                                    uint64_t child_addr);

/**
 * @brief Establece la key final del B-tree
 * 
 * El B-tree tiene N+1 keys para N children.
 * La key final marca el límite superior.
 * 
 * @param btree     Estado del B-tree
 * @param key       Key final
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_btree_set_final_key(hdf5_btree_state_t* btree, uint64_t key);

/**
 * @brief Obtiene el tamaño de un nodo B-tree tipo 0
 * 
 * @param num_entries   Número de entries en el nodo
 * @return              Tamaño en bytes
 */
size_t hdf5_btree_group_node_size(uint16_t num_entries);

/**
 * @brief Escribe el B-tree al archivo
 * 
 * @param btree     Estado del B-tree
 * @param io        Contexto de I/O
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_btree_write(hdf5_btree_state_t* btree,
                                hdf5_io_context_t* io);

/**
 * @brief Obtiene la dirección del B-tree
 * 
 * Solo válido después de llamar hdf5_btree_write().
 * 
 * @param btree     Estado del B-tree
 * @return          Dirección del nodo raíz
 */
uint64_t hdf5_btree_get_address(const hdf5_btree_state_t* btree);

#endif /* HDF5_BTREE_H */