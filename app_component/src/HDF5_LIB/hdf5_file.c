/**
 * @file hdf5_file.c
 * @brief Implementación de la API principal HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_file.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         FUNCIONES INTERNAS                                */
/*===========================================================================*/

/**
 * @brief Extrae el nombre base de un path
 * 
 * Por ejemplo, "/sensores/temp" -> "temp"
 */
static const char* get_basename(const char* path)
{
    const char* last_slash = NULL;
    const char* p = path;
    
    while (*p) {
        if (*p == '/') {
            last_slash = p;
        }
        p++;
    }
    
    if (last_slash != NULL && *(last_slash + 1) != '\0') {
        return last_slash + 1;
    }
    
    return path;
}



/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_file_init(hdf5_file_t* file)
{
    hdf5_status_t status;
    
    if (file == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    hdf5_memset(file, 0, sizeof(hdf5_file_t));
    
    /* Inicializar I/O */
    status = hdf5_io_init(&file->io);
    if (status != HDF5_SUCCESS) return status;
    
    /* Configurar superblock */
    status = hdf5_superblock_config_init(&file->config);
    if (status != HDF5_SUCCESS) return status;
    
    status = hdf5_superblock_init(&file->superblock, &file->config);
    if (status != HDF5_SUCCESS) return status;
    
    /* Inicializar root group */
    status = hdf5_group_init(&file->root_group, "", HDF5_TRUE);
    if (status != HDF5_SUCCESS) return status;
    
    file->num_groups = 0;
    file->num_datasets = 0;
    file->initialized = HDF5_TRUE;
    file->finalized = HDF5_FALSE;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_file_set_write_callback(hdf5_file_t* file, 
                                            hdf5_write_fn write_fn)
{
    if (file == NULL || write_fn == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    return hdf5_io_set_write_callback(&file->io, write_fn);
}

int32_t hdf5_file_create_group(hdf5_file_t* file, const char* path)
{
    hdf5_status_t status;
    hdf5_group_t* group;
    const char* name;
    int32_t idx;
    
    if (file == NULL || path == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (!file->initialized) {
        return HDF5_ERR_INVALID_STATE;
    }
    
    if (file->num_groups >= HDF5_FILE_MAX_GROUPS) {
        return HDF5_ERR_FULL;
    }
    
    /* Obtener nombre base */
    name = get_basename(path);
    
    /* Asignar nuevo grupo */
    idx = (int32_t)file->num_groups;
    group = &file->groups[idx];
    
    /* Inicializar grupo */
    status = hdf5_group_init(group, name, HDF5_FALSE);
    if (status != HDF5_SUCCESS) {
        return (int32_t)status;
    }
    
    file->num_groups++;
    
    return idx;
}

int32_t hdf5_file_create_dataset_1d(hdf5_file_t* file,
                                     int32_t group_idx,
                                     const char* name,
                                     hdf5_type_id_t type_id,
                                     uint64_t count)
{
    uint64_t dims[1];
    dims[0] = count;
    return hdf5_file_create_dataset_nd(file, group_idx, name, type_id, 1, dims);
}

int32_t hdf5_file_create_dataset_nd(hdf5_file_t* file,
                                     int32_t group_idx,
                                     const char* name,
                                     hdf5_type_id_t type_id,
                                     uint8_t rank,
                                     const uint64_t* dims)
{
    hdf5_status_t status;
    hdf5_dataset_t* dset;
    int32_t idx;
    
    HDF5_UNUSED(group_idx);  /* Se usa al escribir */
    
    if (file == NULL || name == NULL || dims == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (!file->initialized) {
        return HDF5_ERR_INVALID_STATE;
    }
    
    if (file->num_datasets >= HDF5_FILE_MAX_DATASETS) {
        return HDF5_ERR_FULL;
    }
    
    /* Asignar nuevo dataset */
    idx = (int32_t)file->num_datasets;
    dset = &file->datasets[idx];
    
    /* Inicializar dataset */
    status = hdf5_dataset_init(dset, name);
    if (status != HDF5_SUCCESS) {
        return (int32_t)status;
    }
    
    /* Configurar dataspace */
    status = hdf5_dataset_set_space(dset, rank, dims);
    if (status != HDF5_SUCCESS) {
        return (int32_t)status;
    }
    
    /* Configurar tipo */
    status = hdf5_dataset_set_type(dset, type_id);
    if (status != HDF5_SUCCESS) {
        return (int32_t)status;
    }
    
    file->num_datasets++;
    
    return idx;
}

hdf5_status_t hdf5_file_write_dataset(hdf5_file_t* file,
                                       int32_t dataset_idx,
                                       const void* data)
{
    hdf5_dataset_t* dset;
    uint64_t data_size;
    uint64_t npoints;
    
    if (file == NULL || data == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (!file->initialized) {
        return HDF5_ERR_INVALID_STATE;
    }
    
    if (dataset_idx < 0 || dataset_idx >= (int32_t)file->num_datasets) {
        return HDF5_ERR_INVALID_PARAM;
    }
    
    dset = &file->datasets[dataset_idx];
    
    /* Calcular tamaño de datos */
    npoints = hdf5_dataspace_get_npoints(&dset->dataspace);
    data_size = npoints * dset->datatype.size;
    dset->data_size = data_size;
    
    /* Guardar puntero a los datos (el usuario debe mantenerlos válidos hasta close) */
    dset->data_ptr = data;
    dset->data_ready = HDF5_TRUE;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_file_close(hdf5_file_t* file)
{
    hdf5_status_t status;
    uint64_t eof;
    int32_t i;
    
    if (file == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (!file->initialized || file->finalized) {
        return HDF5_ERR_INVALID_STATE;
    }
    
    /*
     * =========================================
     * ESTRATEGIA DE ESCRITURA
     * =========================================
     * 
     * El orden de escritura es importante porque necesitamos
     * conocer las direcciones de las estructuras antes de
     * referenciarlas.
     * 
     * 1. Reservar espacio para el superblock (se escribe al final)
     * 2. Escribir datos raw de los datasets
     * 3. Escribir object headers de los datasets
     * 4. Escribir grupos hijos
     * 5. Escribir root group
     * 6. Escribir superblock con direcciones finales
     */
    
    /*
     * PASO 1: Reservar espacio para superblock
     */
    {
        size_t sb_size = hdf5_superblock_v0_size(file->config.sizeof_offset);
        status = hdf5_io_set_offset(&file->io, 0);
        if (status != HDF5_SUCCESS) return status;
        
        /* Escribir ceros como placeholder */
        status = hdf5_io_write_zeros(&file->io, sb_size);
        if (status != HDF5_SUCCESS) return status;
        
        /* Alinear después del superblock */
        status = hdf5_io_write_padding(&file->io, 8);
        if (status != HDF5_SUCCESS) return status;
    }
    
    /*
     * PASO 2: Escribir datos raw de los datasets
     */
    for (i = 0; i < (int32_t)file->num_datasets; i++) {
        hdf5_dataset_t* dset = &file->datasets[i];
        
        if (!dset->data_ready || dset->data_ptr == NULL) {
            continue;
        }
        
        /* Alinear a 8 bytes */
        status = hdf5_io_write_padding(&file->io, 8);
        if (status != HDF5_SUCCESS) return status;
        
        /* Guardar dirección de los datos */
        dset->data_address = hdf5_io_get_offset(&file->io);
        
        /* Escribir datos raw */
        status = hdf5_io_write(&file->io, dset->data_ptr, (size_t)dset->data_size);
        if (status != HDF5_SUCCESS) return status;
        
        dset->data_written = HDF5_TRUE;
    }
    
    /*
     * PASO 3: Escribir object headers de los datasets
     */
    for (i = 0; i < (int32_t)file->num_datasets; i++) {
        hdf5_dataset_t* dset = &file->datasets[i];
        
        if (!dset->data_written) {
            continue;
        }
        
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
        
        /* Alinear */
        status = hdf5_io_write_padding(&file->io, 8);
        if (status != HDF5_SUCCESS) return status;
        
        /* Escribir object header */
        status = hdf5_ohdr_write(&dset->object_header, &file->io);
        if (status != HDF5_SUCCESS) return status;
        
        dset->header_written = HDF5_TRUE;
    }
    
    /*
     * PASO 4: Escribir grupos hijos (no root)
     */
    if (file->num_groups > 0) {
        /* Agregar datasets al primer grupo */
        for (i = 0; i < (int32_t)file->num_datasets; i++) {
            hdf5_dataset_t* dset = &file->datasets[i];
            if (dset->header_written) {
                status = hdf5_group_add_dataset(&file->groups[0], dset);
                if (status != HDF5_SUCCESS) return status;
            }
        }
        
        /* Escribir los grupos hijos */
        for (i = 0; i < (int32_t)file->num_groups; i++) {
            status = hdf5_group_write(&file->groups[i], &file->io);
            if (status != HDF5_SUCCESS) return status;
        }
        
        /* Agregar grupos hijos al root group */
        for (i = 0; i < (int32_t)file->num_groups; i++) {
            status = hdf5_group_add_subgroup(&file->root_group, &file->groups[i]);
            if (status != HDF5_SUCCESS) return status;
        }
    } else {
        /* Sin grupos hijos: datasets van directamente al root */
        for (i = 0; i < (int32_t)file->num_datasets; i++) {
            hdf5_dataset_t* dset = &file->datasets[i];
            if (dset->header_written) {
                status = hdf5_group_add_dataset(&file->root_group, dset);
                if (status != HDF5_SUCCESS) return status;
            }
        }
    }
    
    /*
     * PASO 5: Escribir root group
     */
  
    status = hdf5_io_write_padding(&file->io, 8);
    if (status != HDF5_SUCCESS) return status;

    status = hdf5_group_write(&file->root_group, &file->io);
    if (status != HDF5_SUCCESS) return status;

    #ifdef DEBUG_HDF5
        uint64_t dbg_heap = hdf5_group_get_heap(&file->root_group);
        uint64_t dbg_btree = hdf5_group_get_btree(&file->root_group);
        uint64_t dbg_ohdr = hdf5_group_get_object_header(&file->root_group);
        printf("DEBUG Root Group:\n");
        printf("  Heap:    0x%016llx\n", (unsigned long long)dbg_heap);
        printf("  B-tree:  0x%016llx\n", (unsigned long long)dbg_btree);
        printf("  OHdr:    0x%016llx\n", (unsigned long long)dbg_ohdr);
        if (dbg_ohdr == dbg_btree) {
            printf("ERROR CRÍTICO: OHdr == B-tree!\n");
        return HDF5_ERR_INVALID_STATE;
    }
    #endif
    /*
     * PASO 6: Escribir superblock
     */
    
    /* Configurar direcciones del root group */
/*
 * PASO 6: Escribir superblock
 */

    // Leer direcciones UNA SOLA VEZ, inmediatamente antes de usarlas
    uint64_t final_btree = hdf5_group_get_btree(&file->root_group);
    uint64_t final_heap  = hdf5_group_get_heap(&file->root_group);
    uint64_t final_ohdr  = hdf5_group_get_object_header(&file->root_group);

    // Debug obligatorio
    printf("SUPERBLOCK SETUP:\n");
    printf("  Root Object Header = 0x%016llx\n", (unsigned long long)final_ohdr);
    printf("  Root B-tree        = 0x%016llx\n", (unsigned long long)final_btree);
    printf("  Root Heap          = 0x%016llx\n", (unsigned long long)final_heap);

    // Asignar
    file->superblock.root_group_btree = final_btree;
    file->superblock.root_group_heap = final_heap;
    file->superblock.root_group_object = final_ohdr;

    status = hdf5_superblock_set_root_group(&file->superblock,
                                            final_btree,
                                            final_heap,
                                            final_ohdr);
    if (status != HDF5_SUCCESS) return status;

    /* EOF es la posición actual */
    eof = hdf5_io_get_offset(&file->io);
    file->superblock.eof_address = eof;

    /* Escribir superblock al inicio */
    status = hdf5_superblock_write(&file->superblock, &file->io);
    if (status != HDF5_SUCCESS) return status;

    /* Actualizar EOF */
    status = hdf5_superblock_update_eof(&file->superblock, &file->io, eof);
    if (status != HDF5_SUCCESS) return status;

    
    return HDF5_SUCCESS;
}

uint64_t hdf5_file_get_size(const hdf5_file_t* file)
{
    if (file == NULL) {
        return 0;
    }
    return hdf5_io_get_offset(&file->io);
}