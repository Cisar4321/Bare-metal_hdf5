/**
 * @file hdf5_symbol_table.c
 * @brief Implementación de Symbol Tables HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_symbol_table.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         CONSTANTES LOCALES                                */
/*===========================================================================*/

/* Signature del Symbol Table Node */
static const uint8_t SNOD_SIGNATURE[4] = {
    HDF5_SNOD_SIGNATURE_0, HDF5_SNOD_SIGNATURE_1,
    HDF5_SNOD_SIGNATURE_2, HDF5_SNOD_SIGNATURE_3
};

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_symtab_node_init(hdf5_symtab_node_t* node)
{
    if (node == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    hdf5_memset(node, 0, sizeof(hdf5_symtab_node_t));
    node->address = HDF5_UNDEFINED_ADDR;
    node->num_entries = 0;
    node->written = HDF5_FALSE;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_symtab_add_dataset(hdf5_symtab_node_t* node,
                                       uint64_t name_offset,
                                       uint64_t object_header)
{
    hdf5_symtab_entry_t* entry;
    
    if (node == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (node->num_entries >= HDF5_SNOD_MAX_ENTRIES) {
        return HDF5_ERR_FULL;
    }
    
    entry = &node->entries[node->num_entries];
    entry->name_offset = name_offset;
    entry->object_header = object_header;
    entry->cache_type = HDF5_SYMTAB_CACHE_NONE;  /* Datasets no tienen cache */
    entry->cached_btree = HDF5_UNDEFINED_ADDR;
    entry->cached_heap = HDF5_UNDEFINED_ADDR;
    entry->used = HDF5_TRUE;
    
    node->num_entries++;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_symtab_add_group(hdf5_symtab_node_t* node,
                                     uint64_t name_offset,
                                     uint64_t object_header,
                                     uint64_t btree_addr,
                                     uint64_t heap_addr)
{
    hdf5_symtab_entry_t* entry;
    
    if (node == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (node->num_entries >= HDF5_SNOD_MAX_ENTRIES) {
        return HDF5_ERR_FULL;
    }
    
    entry = &node->entries[node->num_entries];
    entry->name_offset = name_offset;
    entry->object_header = object_header;
    entry->cache_type = HDF5_SYMTAB_CACHE_GROUP;
    entry->cached_btree = btree_addr;
    entry->cached_heap = heap_addr;
    entry->used = HDF5_TRUE;
    
    node->num_entries++;
    
    return HDF5_SUCCESS;
}

size_t hdf5_symtab_entry_size(void)
{
    /*
     * Symbol Table Entry (con offsets de 8 bytes):
     * 
     * Offset  Size  Description
     * ------  ----  -----------
     * 0       8     Link name offset
     * 8       8     Object header address
     * 16      4     Cache type
     * 20      4     Reserved
     * 24      16    Scratch pad (cache info)
     * 
     * Total: 40 bytes
     */
    return 40;
}

size_t hdf5_symtab_node_size(uint16_t num_entries)
{
    /*
     * Symbol Table Node:
     * 
     * Offset  Size  Description
     * ------  ----  -----------
     * 0       4     Signature ("SNOD")
     * 4       1     Version (1)
     * 5       1     Reserved
     * 6       2     Number of symbols
     * 8       var   Symbol table entries
     * 
     * Header: 8 bytes
     * Entries: num_entries * 40 bytes
     */
    return 8 + (size_t)num_entries * hdf5_symtab_entry_size();
}

hdf5_status_t hdf5_symtab_node_write(hdf5_symtab_node_t* node,
                                      hdf5_io_context_t* io)
{
    hdf5_status_t status;
    uint16_t i;
    
    if (node == NULL || io == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    /*
     * =========================================
     * ESCRIBIR SYMBOL TABLE NODE
     * =========================================
     */
    
    /* Alinear a 8 bytes */
    status = hdf5_io_write_padding(io, 8);
    if (status != HDF5_SUCCESS) return status;
    
    /* Guardar dirección */
    node->address = hdf5_io_get_offset(io);
    
    /* 1. Signature (4 bytes) - "SNOD" */
    status = hdf5_io_write(io, SNOD_SIGNATURE, 4);
    if (status != HDF5_SUCCESS) return status;
    
    /* 2. Version (1 byte) */
    status = hdf5_io_write_u8(io, HDF5_SNOD_VERSION);
    if (status != HDF5_SUCCESS) return status;
    
    /* 3. Reserved (1 byte) */
    status = hdf5_io_write_u8(io, 0);
    if (status != HDF5_SUCCESS) return status;
    
    /* 4. Number of symbols (2 bytes) */
    status = hdf5_io_write_u16(io, node->num_entries);
    if (status != HDF5_SUCCESS) return status;
    
    /* 5. Symbol Table Entries */
    for (i = 0; i < node->num_entries; i++) {
        hdf5_symtab_entry_t* entry = &node->entries[i];
        
        /* Link name offset (8 bytes) */
        status = hdf5_io_write_u64(io, entry->name_offset);
        if (status != HDF5_SUCCESS) return status;
        
        /* Object header address (8 bytes) */
        status = hdf5_io_write_u64(io, entry->object_header);
        if (status != HDF5_SUCCESS) return status;
        
        /* Cache type (4 bytes) */
        status = hdf5_io_write_u32(io, entry->cache_type);
        if (status != HDF5_SUCCESS) return status;
        
        /* Reserved (4 bytes) */
        status = hdf5_io_write_u32(io, 0);
        if (status != HDF5_SUCCESS) return status;
        
        /* Scratch pad (16 bytes) */
        if (entry->cache_type == HDF5_SYMTAB_CACHE_GROUP) {
            /* Para grupos: B-tree y heap addresses */
            status = hdf5_io_write_u64(io, entry->cached_btree);
            if (status != HDF5_SUCCESS) return status;
            
            status = hdf5_io_write_u64(io, entry->cached_heap);
            if (status != HDF5_SUCCESS) return status;
        } else {
            /* Sin cache: 16 bytes de ceros */
            status = hdf5_io_write_zeros(io, 16);
            if (status != HDF5_SUCCESS) return status;
        }
    }
    
    node->written = HDF5_TRUE;
    
    return HDF5_SUCCESS;
}

uint64_t hdf5_symtab_node_get_address(const hdf5_symtab_node_t* node)
{
    if (node == NULL) {
        return HDF5_UNDEFINED_ADDR;
    }
    return node->address;
}