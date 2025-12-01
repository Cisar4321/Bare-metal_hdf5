/**
 * @file hdf5_snod.c
 * @brief Implementación del Symbol Table Node
 * 
 * El SNOD contiene entradas que apuntan a objetos (datasets y grupos).
 * 
 * Formato del SNOD:
 * 
 *   Offset 0:  Signature "SNOD" (4 bytes)
 *   Offset 4:  Version (1 byte)
 *   Offset 5:  Reserved (1 byte)
 *   Offset 6:  Number of entries (2 bytes)
 *   Offset 8:  Entries...
 * 
 * Cada entry (40 bytes):
 *   Offset 0:  Name offset in heap (8 bytes)
 *   Offset 8:  Object header address (8 bytes)
 *   Offset 16: Cache type (4 bytes) - 0=nada, 1=grupo
 *   Offset 20: Reserved (4 bytes)
 *   Offset 24: Scratch pad (16 bytes)
 *              Si cache_type=1: B-tree(8) + Heap(8)
 */

#include "hdf5_snod.h"
#include "hdf5_utils.h"

/* Signature "SNOD" */
static const hdf5_u8_t SNOD_SIG[4] = {
    HDF5_SNOD_SIG_0, HDF5_SNOD_SIG_1, HDF5_SNOD_SIG_2, HDF5_SNOD_SIG_3
};

void hdf5_snod_init(hdf5_snod_t* snod)
{
    hdf5_memset(snod, 0, sizeof(hdf5_snod_t));
    snod->address = HDF5_UNDEFINED_ADDR;
}

hdf5_status_t hdf5_snod_add_dataset(hdf5_snod_t* snod,
                                     hdf5_u64_t name_offset,
                                     hdf5_u64_t obj_header_addr)
{
    hdf5_symtab_entry_t* entry;
    
    if (snod->num_entries >= 16) {
        return HDF5_ERR_BUFFER_FULL;
    }
    
    entry = &snod->entries[snod->num_entries];
    entry->name_offset = name_offset;
    entry->obj_header_addr = obj_header_addr;
    entry->cache_type = HDF5_CACHE_TYPE_NOTHING;
    entry->cached_btree = 0;
    entry->cached_heap = 0;
    
    snod->num_entries++;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_snod_add_group(hdf5_snod_t* snod,
                                   hdf5_u64_t name_offset,
                                   hdf5_u64_t obj_header_addr,
                                   hdf5_u64_t btree_addr,
                                   hdf5_u64_t heap_addr)
{
    hdf5_symtab_entry_t* entry;
    
    if (snod->num_entries >= 16) {
        return HDF5_ERR_BUFFER_FULL;
    }
    
    entry = &snod->entries[snod->num_entries];
    entry->name_offset = name_offset;
    entry->obj_header_addr = obj_header_addr;
    entry->cache_type = HDF5_CACHE_TYPE_GROUP;
    entry->cached_btree = btree_addr;
    entry->cached_heap = heap_addr;
    
    snod->num_entries++;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_snod_write(hdf5_snod_t* snod, hdf5_io_t* io,
                               hdf5_size_t node_size)
{
    hdf5_status_t status;
    hdf5_u8_t buf[8];
    hdf5_u16_t i;
    hdf5_size_t written;
    
    /* Alinear a 8 bytes */
    status = hdf5_io_align(io, 8);
    if (status != HDF5_SUCCESS) return status;
    
    /* Guardar dirección */
    snod->address = hdf5_io_tell(io);
    
    /*
     * =========================================
     * ESCRIBIR HEADER (8 bytes)
     * =========================================
     */
    
    /* Signature "SNOD" */
    status = hdf5_io_write(io, SNOD_SIG, 4);
    if (status != HDF5_SUCCESS) return status;
    
    /* Version */
    buf[0] = HDF5_SNOD_VERSION;
    status = hdf5_io_write(io, buf, 1);
    if (status != HDF5_SUCCESS) return status;
    
    /* Reserved */
    buf[0] = 0;
    status = hdf5_io_write(io, buf, 1);
    if (status != HDF5_SUCCESS) return status;
    
    /* Number of entries */
    hdf5_write_u16_le(buf, snod->num_entries);
    status = hdf5_io_write(io, buf, 2);
    if (status != HDF5_SUCCESS) return status;
    
    written = 8;
    
    /*
     * =========================================
     * ESCRIBIR ENTRIES (40 bytes cada una)
     * =========================================
     */
    
    for (i = 0; i < snod->num_entries; i++) {
        hdf5_symtab_entry_t* entry = &snod->entries[i];
        
        /* Name offset (8 bytes) */
        hdf5_write_u64_le(buf, entry->name_offset);
        status = hdf5_io_write(io, buf, 8);
        if (status != HDF5_SUCCESS) return status;
        
        /* Object header address (8 bytes) */
        hdf5_write_u64_le(buf, entry->obj_header_addr);
        status = hdf5_io_write(io, buf, 8);
        if (status != HDF5_SUCCESS) return status;
        
        /* Cache type (4 bytes) */
        hdf5_write_u32_le(buf, entry->cache_type);
        status = hdf5_io_write(io, buf, 4);
        if (status != HDF5_SUCCESS) return status;
        
        /* Reserved (4 bytes) */
        status = hdf5_io_write_zeros(io, 4);
        if (status != HDF5_SUCCESS) return status;
        
        /* Scratch pad (16 bytes) */
        if (entry->cache_type == HDF5_CACHE_TYPE_GROUP) {
            /* B-tree address */
            hdf5_write_u64_le(buf, entry->cached_btree);
            status = hdf5_io_write(io, buf, 8);
            if (status != HDF5_SUCCESS) return status;
            
            /* Heap address */
            hdf5_write_u64_le(buf, entry->cached_heap);
            status = hdf5_io_write(io, buf, 8);
            if (status != HDF5_SUCCESS) return status;
        } else {
            /* Ceros para datasets */
            status = hdf5_io_write_zeros(io, 16);
            if (status != HDF5_SUCCESS) return status;
        }
        
        written += 40;
    }
    
    /*
     * =========================================
     * PADDING
     * =========================================
     */
    
    if (node_size > written) {
        status = hdf5_io_write_zeros(io, node_size - written);
        if (status != HDF5_SUCCESS) return status;
    }
    
    return HDF5_SUCCESS;
}

hdf5_u64_t hdf5_snod_get_address(const hdf5_snod_t* snod)
{
    return snod->address;
}