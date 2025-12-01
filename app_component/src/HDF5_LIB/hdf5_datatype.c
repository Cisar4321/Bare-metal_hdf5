/**
 * @file hdf5_datatype.c
 * @brief Implementación de Datatypes HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_datatype.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         TABLA DE TIPOS                                    */
/*===========================================================================*/

static const hdf5_datatype_t predefined_types[HDF5_TYPE_COUNT] = {
    /* HDF5_TYPE_INT8 */
    { HDF5_TYPE_INT8,    HDF5_DATATYPE_CLASS_FIXED, 1, HDF5_TRUE },
    /* HDF5_TYPE_UINT8 */
    { HDF5_TYPE_UINT8,   HDF5_DATATYPE_CLASS_FIXED, 1, HDF5_FALSE },
    /* HDF5_TYPE_INT16 */
    { HDF5_TYPE_INT16,   HDF5_DATATYPE_CLASS_FIXED, 2, HDF5_TRUE },
    /* HDF5_TYPE_UINT16 */
    { HDF5_TYPE_UINT16,  HDF5_DATATYPE_CLASS_FIXED, 2, HDF5_FALSE },
    /* HDF5_TYPE_INT32 */
    { HDF5_TYPE_INT32,   HDF5_DATATYPE_CLASS_FIXED, 4, HDF5_TRUE },
    /* HDF5_TYPE_UINT32 */
    { HDF5_TYPE_UINT32,  HDF5_DATATYPE_CLASS_FIXED, 4, HDF5_FALSE },
    /* HDF5_TYPE_INT64 */
    { HDF5_TYPE_INT64,   HDF5_DATATYPE_CLASS_FIXED, 8, HDF5_TRUE },
    /* HDF5_TYPE_UINT64 */
    { HDF5_TYPE_UINT64,  HDF5_DATATYPE_CLASS_FIXED, 8, HDF5_FALSE },
    /* HDF5_TYPE_FLOAT32 */
    { HDF5_TYPE_FLOAT32, HDF5_DATATYPE_CLASS_FLOAT, 4, HDF5_FALSE },
    /* HDF5_TYPE_FLOAT64 */
    { HDF5_TYPE_FLOAT64, HDF5_DATATYPE_CLASS_FLOAT, 8, HDF5_FALSE }
};

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_datatype_get(hdf5_type_id_t type_id, hdf5_datatype_t* dtype)
{
    if (dtype == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (type_id >= HDF5_TYPE_COUNT) {
        return HDF5_ERR_INVALID_PARAM;
    }
    
    hdf5_memcpy(dtype, &predefined_types[type_id], sizeof(hdf5_datatype_t));
    
    return HDF5_SUCCESS;
}

uint32_t hdf5_datatype_size(hdf5_type_id_t type_id)
{
    if (type_id >= HDF5_TYPE_COUNT) {
        return 0;
    }
    
    return predefined_types[type_id].size;
}

hdf5_bool_t hdf5_datatype_is_float(hdf5_type_id_t type_id)
{
    if (type_id >= HDF5_TYPE_COUNT) {
        return HDF5_FALSE;
    }
    
    return (predefined_types[type_id].dtype_class == HDF5_DATATYPE_CLASS_FLOAT) 
           ? HDF5_TRUE : HDF5_FALSE;
}

hdf5_bool_t hdf5_datatype_is_integer(hdf5_type_id_t type_id)
{
    if (type_id >= HDF5_TYPE_COUNT) {
        return HDF5_FALSE;
    }
    
    return (predefined_types[type_id].dtype_class == HDF5_DATATYPE_CLASS_FIXED) 
           ? HDF5_TRUE : HDF5_FALSE;
}