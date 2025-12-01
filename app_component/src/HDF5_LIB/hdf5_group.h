/**
 * @file hdf5_group.h
 * @brief Manejo de Grupos HDF5
 * 
 * Un Grupo es un contenedor que puede tener otros grupos y datasets.
 * Es similar a un directorio en un sistema de archivos.
 * 
 * Cada grupo tiene:
 * - Object Header con Symbol Table message
 * - B-tree para indexar objetos hijos
 * - Local Heap para almacenar nombres de hijos
 * - Symbol Table Node con las entries de los hijos
 * 
 * El root group del archivo es especial: su symbol table entry
 * está en el superblock.
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_GROUP_H
#define HDF5_GROUP_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"
#include "../HDF5_STRUC/hdf5_master_structs.h"
#include "hdf5_io.h"
#include "hdf5_object_header.h"
#include "hdf5_btree.h"
#include "hdf5_heap.h"
#include "hdf5_symbol_table.h"
#include "hdf5_dataset.h"

/*===========================================================================*/
/*                         CONFIGURACIÓN                                     */
/*===========================================================================*/

/**
 * @brief Máximo número de hijos por grupo
 */
#define HDF5_GROUP_MAX_CHILDREN     32

/**
 * @brief Tamaño del buffer del heap del grupo
 */
#define HDF5_GROUP_HEAP_SIZE        1024

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Tipo de hijo en el grupo
 */
typedef enum {
    HDF5_CHILD_NONE = 0,
    HDF5_CHILD_DATASET,
    HDF5_CHILD_GROUP
} hdf5_child_type_t;

/**
 * @brief Información de un hijo del grupo
 */
typedef struct {
    hdf5_child_type_t   type;           /* Tipo de hijo */
    char                name[64];       /* Nombre */
    uint64_t            name_offset;    /* Offset en el heap */
    uint64_t            object_header;  /* Dirección del object header */
    
    /* Para grupos hijos */
    uint64_t            btree_addr;     /* B-tree del grupo hijo */
    uint64_t            heap_addr;      /* Heap del grupo hijo */
    
    hdf5_bool_t         used;
} hdf5_group_child_t;

/**
 * @brief Estado del Grupo
 */
typedef struct {
    char                name[64];       /* Nombre del grupo */
    hdf5_bool_t         is_root;        /* Es el root group? */
    
    /* Object Header */
    hdf5_ohdr_state_t   object_header;
    
    /* B-tree */
    hdf5_btree_state_t  btree;
    
    /* Local Heap */
    hdf5_heap_state_t   heap;
    uint8_t             heap_buffer[HDF5_GROUP_HEAP_SIZE];
    
    /* Symbol Table Node */
    hdf5_symtab_node_t  symtab;
    
    /* Hijos */
    hdf5_group_child_t  children[HDF5_GROUP_MAX_CHILDREN];
    uint16_t            num_children;
    
    /* Estado */
    hdf5_bool_t         written;
} hdf5_group_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Inicializa un grupo
 * 
 * @param group     Puntero al grupo
 * @param name      Nombre del grupo (vacío para root)
 * @param is_root   Es el root group?
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_group_init(hdf5_group_t* group, 
                               const char* name,
                               hdf5_bool_t is_root);

/**
 * @brief Registra un dataset como hijo del grupo
 * 
 * NOTA: El dataset debe haber sido escrito primero.
 * 
 * @param group     Grupo padre
 * @param dset      Dataset a agregar
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_group_add_dataset(hdf5_group_t* group,
                                      const hdf5_dataset_t* dset);

/**
 * @brief Registra un subgrupo como hijo
 * 
 * NOTA: El subgrupo debe haber sido escrito primero.
 * 
 * @param group     Grupo padre
 * @param child     Subgrupo a agregar
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_group_add_subgroup(hdf5_group_t* group,
                                       const hdf5_group_t* child);

/**
 * @brief Escribe el grupo al archivo
 * 
 * Esto escribe:
 * 1. Local Heap con nombres de hijos
 * 2. Symbol Table Node con entries
 * 3. B-tree apuntando al symbol table node
 * 4. Object Header con symbol table message
 * 
 * @param group     Grupo
 * @param io        Contexto de I/O
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_group_write(hdf5_group_t* group,
                                hdf5_io_context_t* io);

/**
 * @brief Obtiene la dirección del object header
 * 
 * @param group     Grupo
 * @return          Dirección
 */
uint64_t hdf5_group_get_object_header(const hdf5_group_t* group);

/**
 * @brief Obtiene la dirección del B-tree
 * 
 * @param group     Grupo
 * @return          Dirección
 */
uint64_t hdf5_group_get_btree(const hdf5_group_t* group);

/**
 * @brief Obtiene la dirección del local heap
 * 
 * @param group     Grupo
 * @return          Dirección
 */
uint64_t hdf5_group_get_heap(const hdf5_group_t* group);

#endif /* HDF5_GROUP_H */