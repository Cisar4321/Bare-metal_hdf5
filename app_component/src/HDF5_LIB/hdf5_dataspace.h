/**
 * @file hdf5_dataspace.h
 * @brief Manejo de Dataspaces HDF5
 * 
 * Un Dataspace define la forma de los datos:
 * - Scalar: un solo elemento
 * - Simple: array N-dimensional
 * - Null: sin datos
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_DATASPACE_H
#define HDF5_DATASPACE_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"
#include "../HDF5_STRUC/hdf5_master_structs.h"

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Estado del Dataspace
 */
typedef struct {
    uint8_t     type;                   /* Tipo (scalar, simple, null) */
    uint8_t     rank;                   /* Número de dimensiones */
    uint64_t    dims[HDF5_MAX_DIMS];    /* Dimensiones actuales */
    uint64_t    max_dims[HDF5_MAX_DIMS]; /* Dimensiones máximas */
    hdf5_bool_t has_max_dims;           /* Tiene max_dims diferentes? */
} hdf5_dataspace_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Crea un dataspace escalar
 * 
 * @param dspace    Puntero al dataspace
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_dataspace_create_scalar(hdf5_dataspace_t* dspace);

/**
 * @brief Crea un dataspace simple (N-dimensional)
 * 
 * @param dspace    Puntero al dataspace
 * @param rank      Número de dimensiones
 * @param dims      Array de dimensiones
 * @param max_dims  Array de dimensiones máximas (NULL = igual a dims)
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_dataspace_create_simple(hdf5_dataspace_t* dspace,
                                            uint8_t rank,
                                            const uint64_t* dims,
                                            const uint64_t* max_dims);

/**
 * @brief Crea un dataspace 1D
 * 
 * Helper para crear un dataspace unidimensional.
 * 
 * @param dspace    Puntero al dataspace
 * @param size      Número de elementos
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_dataspace_create_1d(hdf5_dataspace_t* dspace, uint64_t size);

/**
 * @brief Obtiene el número total de elementos
 * 
 * @param dspace    Dataspace
 * @return          Número de elementos
 */
uint64_t hdf5_dataspace_get_npoints(const hdf5_dataspace_t* dspace);

/**
 * @brief Obtiene el rank (número de dimensiones)
 * 
 * @param dspace    Dataspace
 * @return          Rank
 */
uint8_t hdf5_dataspace_get_rank(const hdf5_dataspace_t* dspace);

#endif /* HDF5_DATASPACE_H */