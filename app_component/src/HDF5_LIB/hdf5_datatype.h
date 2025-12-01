/**
 * @file hdf5_datatype.h
 * @brief Manejo de Datatypes HDF5
 * 
 * Define los tipos de datos soportados:
 * - Enteros: int8, int16, int32, int64 (signed/unsigned)
 * - Punto flotante: float, double
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_DATATYPE_H
#define HDF5_DATATYPE_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"

/*===========================================================================*/
/*                         TIPOS PREDEFINIDOS                                */
/*===========================================================================*/

/**
 * @brief Identificadores de tipos predefinidos
 */
typedef enum {
    HDF5_TYPE_INT8 = 0,
    HDF5_TYPE_UINT8,
    HDF5_TYPE_INT16,
    HDF5_TYPE_UINT16,
    HDF5_TYPE_INT32,
    HDF5_TYPE_UINT32,
    HDF5_TYPE_INT64,
    HDF5_TYPE_UINT64,
    HDF5_TYPE_FLOAT32,
    HDF5_TYPE_FLOAT64,
    HDF5_TYPE_COUNT
} hdf5_type_id_t;

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Información de un datatype
 */
typedef struct {
    hdf5_type_id_t  type_id;        /* ID del tipo */
    uint8_t         dtype_class;     /* Clase HDF5 (fixed-point, float) */
    uint32_t        size;            /* Tamaño en bytes */
    hdf5_bool_t     is_signed;       /* Es signed? (solo para enteros) */
} hdf5_datatype_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Obtiene información de un tipo predefinido
 * 
 * @param type_id   ID del tipo
 * @param dtype     [out] Información del tipo
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_datatype_get(hdf5_type_id_t type_id, hdf5_datatype_t* dtype);

/**
 * @brief Obtiene el tamaño de un tipo
 * 
 * @param type_id   ID del tipo
 * @return          Tamaño en bytes (0 si error)
 */
uint32_t hdf5_datatype_size(hdf5_type_id_t type_id);

/**
 * @brief Verifica si un tipo es de punto flotante
 * 
 * @param type_id   ID del tipo
 * @return          HDF5_TRUE si es float/double
 */
hdf5_bool_t hdf5_datatype_is_float(hdf5_type_id_t type_id);

/**
 * @brief Verifica si un tipo es entero
 * 
 * @param type_id   ID del tipo
 * @return          HDF5_TRUE si es entero
 */
hdf5_bool_t hdf5_datatype_is_integer(hdf5_type_id_t type_id);

#endif /* HDF5_DATATYPE_H */