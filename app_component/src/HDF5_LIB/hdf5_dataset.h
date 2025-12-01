/**
 * @file hdf5_dataset.h
 * @brief Manejo de Datasets HDF5
 * 
 * Un Dataset es un array multidimensional con tipo de datos asociado.
 * 
 * El Object Header de un dataset contiene:
 * - Dataspace message: forma del array
 * - Datatype message: tipo de cada elemento
 * - Fill value message: valor por defecto
 * - Data layout message: dónde están los datos
 * 
 * Los datos pueden estar:
 * - Compact: dentro del object header (muy pequeños)
 * - Contiguous: en un bloque contiguo (lo más común)
 * - Chunked: divididos en chunks (para datasets grandes/extensibles)
 * 
 * Esta implementación usa layout contiguous.
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_DATASET_H
#define HDF5_DATASET_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"
#include "../HDF5_STRUC/hdf5_master_structs.h"
#include "hdf5_io.h"
#include "hdf5_dataspace.h"
#include "hdf5_datatype.h"
#include "hdf5_object_header.h"

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Estado del Dataset
 */
typedef struct {
    char                name[64];       /* Nombre del dataset */
    hdf5_dataspace_t    dataspace;      /* Forma de los datos */
    hdf5_datatype_t     datatype;       /* Tipo de datos */
    hdf5_ohdr_state_t   object_header;  /* Object header */
    
    uint64_t            data_address;   /* Dirección de los datos raw */
    uint64_t            data_size;      /* Tamaño de los datos */
    
    const void*         data_ptr;       /* Puntero a datos (temporal) */
    hdf5_bool_t         data_ready;     /* Datos listos para escribir? */
    hdf5_bool_t         header_written; /* Object header escrito? */
    hdf5_bool_t         data_written;   /* Datos escritos? */
} hdf5_dataset_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Inicializa un dataset
 * 
 * @param dset      Puntero al dataset
 * @param name      Nombre del dataset
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_dataset_init(hdf5_dataset_t* dset, const char* name);

/**
 * @brief Configura el dataspace del dataset
 * 
 * @param dset      Dataset
 * @param rank      Número de dimensiones
 * @param dims      Array de dimensiones
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_dataset_set_space(hdf5_dataset_t* dset,
                                      uint8_t rank,
                                      const uint64_t* dims);

/**
 * @brief Configura el dataspace 1D
 * 
 * @param dset      Dataset
 * @param size      Número de elementos
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_dataset_set_space_1d(hdf5_dataset_t* dset, uint64_t size);

/**
 * @brief Configura el tipo de datos
 * 
 * @param dset      Dataset
 * @param type_id   ID del tipo de datos
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_dataset_set_type(hdf5_dataset_t* dset, hdf5_type_id_t type_id);

/**
 * @brief Escribe el dataset completo (header + datos)
 * 
 * Esta función:
 * 1. Reserva espacio para los datos raw
 * 2. Construye el object header con los messages necesarios
 * 3. Escribe el object header
 * 4. Escribe los datos raw
 * 
 * @param dset      Dataset
 * @param io        Contexto de I/O
 * @param data      Puntero a los datos a escribir
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_dataset_write(hdf5_dataset_t* dset,
                                  hdf5_io_context_t* io,
                                  const void* data);

/**
 * @brief Obtiene la dirección del object header del dataset
 * 
 * @param dset      Dataset
 * @return          Dirección
 */
uint64_t hdf5_dataset_get_object_header(const hdf5_dataset_t* dset);

/**
 * @brief Obtiene el tamaño total de los datos
 * 
 * @param dset      Dataset
 * @return          Tamaño en bytes
 */
uint64_t hdf5_dataset_get_data_size(const hdf5_dataset_t* dset);

#endif /* HDF5_DATASET_H */