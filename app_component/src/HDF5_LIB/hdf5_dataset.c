/**
 * @file hdf5_dataset.c
 * @brief Implementación de Datasets HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_dataset.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_dataset_init(hdf5_dataset_t* dset, const char* name)
{
    if (dset == NULL || name == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    hdf5_memset(dset, 0, sizeof(hdf5_dataset_t));
    
    hdf5_strncpy(dset->name, name, sizeof(dset->name));
    
    dset->data_address = HDF5_UNDEFINED_ADDR;
    dset->data_size = 0;
    dset->data_ptr = NULL;
    dset->data_ready = HDF5_FALSE;
    dset->header_written = HDF5_FALSE;
    dset->data_written = HDF5_FALSE;
    
    /* Inicializar object header */
    hdf5_ohdr_init(&dset->object_header);
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_dataset_set_space(hdf5_dataset_t* dset,
                                      uint8_t rank,
                                      const uint64_t* dims)
{
    if (dset == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    return hdf5_dataspace_create_simple(&dset->dataspace, rank, dims, NULL);
}

hdf5_status_t hdf5_dataset_set_space_1d(hdf5_dataset_t* dset, uint64_t size)
{
    if (dset == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    return hdf5_dataspace_create_1d(&dset->dataspace, size);
}

hdf5_status_t hdf5_dataset_set_type(hdf5_dataset_t* dset, hdf5_type_id_t type_id)
{
    if (dset == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    return hdf5_datatype_get(type_id, &dset->datatype);
}

hdf5_status_t hdf5_dataset_write(hdf5_dataset_t* dset,
                                  hdf5_io_context_t* io,
                                  const void* data)
{
    hdf5_status_t status;
    uint64_t npoints;
    uint64_t data_size;
    uint64_t data_offset;
    uint64_t header_offset;
    
    if (dset == NULL || io == NULL || data == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    /*
     * =========================================
     * CALCULAR TAMAÑO DE DATOS
     * =========================================
     */
    npoints = hdf5_dataspace_get_npoints(&dset->dataspace);
    if (npoints == 0) {
        return HDF5_ERR_INVALID_STATE;
    }
    
    data_size = npoints * dset->datatype.size;
    dset->data_size = data_size;
    
    /*
     * =========================================
     * PASO 1: RESERVAR ESPACIO PARA DATOS
     * =========================================
     * 
     * Primero escribimos los datos raw, luego el object header.
     * Esto nos permite saber la dirección de los datos antes
     * de escribir el message de layout.
     */
    
    /* Alinear a 8 bytes */
    status = hdf5_io_write_padding(io, 8);
    if (status != HDF5_SUCCESS) return status;
    
    /* Guardar dirección de los datos */
    data_offset = hdf5_io_get_offset(io);
    dset->data_address = data_offset;
    
    /* Escribir datos raw */
    status = hdf5_io_write(io, data, (size_t)data_size);
    if (status != HDF5_SUCCESS) return status;
    
    dset->data_written = HDF5_TRUE;
    
    /*
     * =========================================
     * PASO 2: CONSTRUIR OBJECT HEADER
     * =========================================
     */
    
    /* Reinicializar object header */
    hdf5_ohdr_init(&dset->object_header);
    
    /* Message 1: Dataspace */
    status = hdf5_ohdr_add_dataspace(&dset->object_header,
                                     dset->dataspace.rank,
                                     dset->dataspace.dims,
                                     NULL);
    if (status != HDF5_SUCCESS) return status;
    
    /* Message 2: Datatype */
    if (dset->datatype.dtype_class == HDF5_DATATYPE_CLASS_FIXED) {
        status = hdf5_ohdr_add_datatype_int(&dset->object_header,
                                            dset->datatype.size,
                                            dset->datatype.is_signed);
    } else {
        status = hdf5_ohdr_add_datatype_float(&dset->object_header,
                                              dset->datatype.size);
    }
    if (status != HDF5_SUCCESS) return status;
    
    /* Message 3: Fill Value */
    status = hdf5_ohdr_add_fill_value(&dset->object_header);
    if (status != HDF5_SUCCESS) return status;
    
    /* Message 4: Data Layout */
    status = hdf5_ohdr_add_layout_contiguous(&dset->object_header,
                                             dset->data_address,
                                             dset->data_size);
    if (status != HDF5_SUCCESS) return status;
    
    /*
     * =========================================
     * PASO 3: ESCRIBIR OBJECT HEADER
     * =========================================
     */
    
    /* Alinear */
    status = hdf5_io_write_padding(io, 8);
    if (status != HDF5_SUCCESS) return status;
    
    header_offset = hdf5_io_get_offset(io);
    HDF5_UNUSED(header_offset);
    
    status = hdf5_ohdr_write(&dset->object_header, io);
    if (status != HDF5_SUCCESS) return status;
    
    dset->header_written = HDF5_TRUE;
    
    return HDF5_SUCCESS;
}

uint64_t hdf5_dataset_get_object_header(const hdf5_dataset_t* dset)
{
    if (dset == NULL) {
        return HDF5_UNDEFINED_ADDR;
    }
    return hdf5_ohdr_get_address(&dset->object_header);
}

uint64_t hdf5_dataset_get_data_size(const hdf5_dataset_t* dset)
{
    if (dset == NULL) {
        return 0;
    }
    return dset->data_size;
}