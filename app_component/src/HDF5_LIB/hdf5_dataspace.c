/**
 * @file hdf5_dataspace.c
 * @brief Implementación de Dataspaces HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_dataspace.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_dataspace_create_scalar(hdf5_dataspace_t* dspace)
{
    if (dspace == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    hdf5_memset(dspace, 0, sizeof(hdf5_dataspace_t));
    
    dspace->type = HDF5_DATASPACE_SCALAR;
    dspace->rank = 0;
    dspace->has_max_dims = HDF5_FALSE;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_dataspace_create_simple(hdf5_dataspace_t* dspace,
                                            uint8_t rank,
                                            const uint64_t* dims,
                                            const uint64_t* max_dims)
{
    uint8_t i;
    
    if (dspace == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (rank > 0 && dims == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (rank > HDF5_MAX_DIMS) {
        return HDF5_ERR_INVALID_PARAM;
    }
    
    hdf5_memset(dspace, 0, sizeof(hdf5_dataspace_t));
    
    dspace->type = HDF5_DATASPACE_SIMPLE;
    dspace->rank = rank;
    
    /* Copiar dimensiones */
    for (i = 0; i < rank; i++) {
        dspace->dims[i] = dims[i];
    }
    
    /* Copiar max_dims si se proporcionaron */
    if (max_dims != NULL) {
        dspace->has_max_dims = HDF5_TRUE;
        for (i = 0; i < rank; i++) {
            dspace->max_dims[i] = max_dims[i];
        }
    } else {
        dspace->has_max_dims = HDF5_FALSE;
        for (i = 0; i < rank; i++) {
            dspace->max_dims[i] = dims[i];
        }
    }
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_dataspace_create_1d(hdf5_dataspace_t* dspace, uint64_t size)
{
    uint64_t dims[1];
    
    if (dspace == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    dims[0] = size;
    return hdf5_dataspace_create_simple(dspace, 1, dims, NULL);
}

uint64_t hdf5_dataspace_get_npoints(const hdf5_dataspace_t* dspace)
{
    uint64_t total = 1;
    uint8_t i;
    
    if (dspace == NULL) {
        return 0;
    }
    
    if (dspace->type == HDF5_DATASPACE_SCALAR) {
        return 1;
    }
    
    if (dspace->type == HDF5_DATASPACE_NULL) {
        return 0;
    }
    
    for (i = 0; i < dspace->rank; i++) {
        if (dspace->dims[i] == HDF5_UNLIMITED) {
            return 0;  /* No se puede calcular */
        }
        total *= dspace->dims[i];
    }
    
    return total;
}

uint8_t hdf5_dataspace_get_rank(const hdf5_dataspace_t* dspace)
{
    if (dspace == NULL) {
        return 0;
    }
    return dspace->rank;
}