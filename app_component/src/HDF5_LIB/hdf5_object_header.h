/**
 * @file hdf5_object_header.h
 * @brief Manejo de Object Headers HDF5
 * 
 * Todo objeto HDF5 (grupo, dataset, datatype nombrado) tiene un
 * Object Header que contiene metadatos en forma de "messages".
 * 
 * Object Header versión 1:
 * - Prefix: version, num_messages, ref_count, header_size
 * - Messages: cada uno con type, size, flags, data
 * 
 * Tipos de messages soportados:
 * - NIL (0x0000): Padding/deleted
 * - Dataspace (0x0001): Dimensiones del dataset
 * - Datatype (0x0003): Tipo de datos
 * - Fill Value (0x0005): Valor de relleno
 * - Data Layout (0x0008): Ubicación de los datos
 * - Symbol Table (0x0011): Para grupos (B-tree + heap)
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_OBJECT_HEADER_H
#define HDF5_OBJECT_HEADER_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"
#include "../HDF5_STRUC/hdf5_master_structs.h"
#include "hdf5_io.h"

/*===========================================================================*/
/*                         CONFIGURACIÓN                                     */
/*===========================================================================*/

/**
 * @brief Máximo número de messages en un object header
 */
#define HDF5_OHDR_MAX_MESSAGES      16

/**
 * @brief Tamaño máximo de un message
 */
#define HDF5_OHDR_MAX_MSG_SIZE      256

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Message en el Object Header
 */
typedef struct {
    uint16_t    type;                           /* Tipo de message */
    uint16_t    size;                           /* Tamaño de los datos */
    uint8_t     flags;                          /* Flags */
    uint8_t     data[HDF5_OHDR_MAX_MSG_SIZE];   /* Datos del message */
    hdf5_bool_t used;                           /* En uso? */
} hdf5_ohdr_message_t;

/**
 * @brief Estado del Object Header
 */
typedef struct {
    uint64_t            address;            /* Dirección del header */
    uint8_t             version;            /* Versión (1) */
    uint16_t            num_messages;       /* Número de messages */
    uint32_t            ref_count;          /* Reference count */
    uint32_t            header_size;        /* Tamaño total de messages */
    
    hdf5_ohdr_message_t messages[HDF5_OHDR_MAX_MESSAGES];
    
    hdf5_bool_t         written;            /* Ya se escribió? */
} hdf5_ohdr_state_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Inicializa un Object Header
 * 
 * @param ohdr      Puntero al object header
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_ohdr_init(hdf5_ohdr_state_t* ohdr);

/**
 * @brief Agrega un message de Symbol Table (para grupos)
 * 
 * @param ohdr          Object header
 * @param btree_addr    Dirección del B-tree
 * @param heap_addr     Dirección del local heap
 * @return              HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_ohdr_add_symbol_table(hdf5_ohdr_state_t* ohdr,
                                          uint64_t btree_addr,
                                          uint64_t heap_addr);

/**
 * @brief Agrega un message de Dataspace
 * 
 * @param ohdr      Object header
 * @param rank      Número de dimensiones (0 para escalar)
 * @param dims      Array de dimensiones
 * @param max_dims  Array de dimensiones máximas (NULL si iguales a dims)
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_ohdr_add_dataspace(hdf5_ohdr_state_t* ohdr,
                                       uint8_t rank,
                                       const uint64_t* dims,
                                       const uint64_t* max_dims);

/**
 * @brief Agrega un message de Datatype para enteros
 * 
 * @param ohdr      Object header
 * @param size      Tamaño en bytes (1, 2, 4, 8)
 * @param is_signed Es signed?
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_ohdr_add_datatype_int(hdf5_ohdr_state_t* ohdr,
                                          uint32_t size,
                                          hdf5_bool_t is_signed);

/**
 * @brief Agrega un message de Datatype para float/double
 * 
 * @param ohdr      Object header
 * @param size      Tamaño en bytes (4 para float, 8 para double)
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_ohdr_add_datatype_float(hdf5_ohdr_state_t* ohdr,
                                            uint32_t size);

/**
 * @brief Agrega un message de Fill Value (versión simple)
 * 
 * @param ohdr      Object header
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_ohdr_add_fill_value(hdf5_ohdr_state_t* ohdr);

/**
 * @brief Agrega un message de Data Layout (contiguous)
 * 
 * @param ohdr          Object header
 * @param data_addr     Dirección de los datos raw
 * @param data_size     Tamaño de los datos
 * @return              HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_ohdr_add_layout_contiguous(hdf5_ohdr_state_t* ohdr,
                                               uint64_t data_addr,
                                               uint64_t data_size);

/**
 * @brief Agrega padding (NIL messages) para alinear
 * 
 * @param ohdr          Object header
 * @param padding_size  Tamaño del padding
 * @return              HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_ohdr_add_nil(hdf5_ohdr_state_t* ohdr, uint16_t padding_size);

/**
 * @brief Calcula el tamaño total del object header
 * 
 * @param ohdr      Object header
 * @return          Tamaño en bytes
 */
size_t hdf5_ohdr_total_size(const hdf5_ohdr_state_t* ohdr);

/**
 * @brief Escribe el Object Header al archivo
 * 
 * @param ohdr      Object header
 * @param io        Contexto de I/O
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_ohdr_write(hdf5_ohdr_state_t* ohdr,
                               hdf5_io_context_t* io);

/**
 * @brief Obtiene la dirección del object header
 * 
 * @param ohdr      Object header
 * @return          Dirección
 */
uint64_t hdf5_ohdr_get_address(const hdf5_ohdr_state_t* ohdr);

#endif /* HDF5_OBJECT_HEADER_H */