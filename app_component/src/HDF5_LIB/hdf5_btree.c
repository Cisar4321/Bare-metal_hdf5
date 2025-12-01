/**
 * @file hdf5_btree.c
 * @brief Implementación del B-tree versión 1 para HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_btree.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         CONSTANTES LOCALES                                */
/*===========================================================================*/

/* Signature del B-tree Node */
static const uint8_t BTREE_SIGNATURE[4] = {
    HDF5_BTREE_SIGNATURE_0, HDF5_BTREE_SIGNATURE_1,
    HDF5_BTREE_SIGNATURE_2, HDF5_BTREE_SIGNATURE_3
};

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_btree_init_group(hdf5_btree_state_t* btree)
{
    if (btree == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    hdf5_memset(btree, 0, sizeof(hdf5_btree_state_t));
    
    btree->address = HDF5_UNDEFINED_ADDR;
    btree->node_type = HDF5_BTREE_TYPE_GROUP;
    btree->node_level = 0;  /* Nodo hoja */
    btree->entries_used = 0;
    btree->left_sibling = HDF5_UNDEFINED_ADDR;
    btree->right_sibling = HDF5_UNDEFINED_ADDR;
    btree->final_key = 0;
    btree->written = HDF5_FALSE;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_btree_add_entry(hdf5_btree_state_t* btree,
                                    uint64_t key,
                                    uint64_t child_addr)
{
    if (btree == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (btree->entries_used >= HDF5_BTREE_MAX_ENTRIES) {
        return HDF5_ERR_FULL;
    }
    
    /* Agregar la entry */
    btree->entries[btree->entries_used].key = key;
    btree->entries[btree->entries_used].child = child_addr;
    btree->entries_used++;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_btree_set_final_key(hdf5_btree_state_t* btree, uint64_t key)
{
    if (btree == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    btree->final_key = key;
    return HDF5_SUCCESS;
}

size_t hdf5_btree_group_node_size(uint16_t num_entries)
{
    /*
     * B-tree Node para grupos (type 0):
     * 
     * Offset  Size  Description
     * ------  ----  -----------
     * 0       4     Signature ("TREE")
     * 4       1     Node type (0)
     * 5       1     Node level
     * 6       2     Entries used
     * 8       8     Left sibling address
     * 16      8     Right sibling address
     * 24      ...   Keys and child pointers
     * 
     * Para cada entry:
     * - Key: 8 bytes (offset en local heap)
     * 
     * Luego:
     * - Child pointer: 8 bytes cada uno (num_entries total)
     * - Key final: 8 bytes
     * 
     * Layout de keys/children para N entries:
     * Key[0], Key[1], ..., Key[N-1], Key[N] (N+1 keys)
     * Child[0], Child[1], ..., Child[N-1] (N children)
     * 
     * Pero en el formato real, es:
     * Key[0], Child[0], Key[1], Child[1], ... Key[N]
     * 
     * Tamaño de cada par key+child = 8 + 8 = 16 bytes
     * Más la key final = 8 bytes
     */
    
    size_t header_size = 24;  /* Signature + type + level + entries + siblings */
    size_t entries_size = (size_t)num_entries * 16;  /* key + child por entry */
    size_t final_key_size = 8;  /* Key final */
    
    return header_size + entries_size + final_key_size;
}

hdf5_status_t hdf5_btree_write(hdf5_btree_state_t* btree,
                                hdf5_io_context_t* io)
{
    hdf5_status_t status;
    uint16_t i;
    
    if (btree == NULL || io == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    /*
     * =========================================
     * ESCRIBIR B-TREE NODE
     * =========================================
     */
    
    /* Alinear a 8 bytes */
    status = hdf5_io_write_padding(io, 8);
    if (status != HDF5_SUCCESS) return status;
    
    /* Guardar dirección */
    btree->address = hdf5_io_get_offset(io);
    
    /* 1. Signature (4 bytes) - "TREE" */
    status = hdf5_io_write(io, BTREE_SIGNATURE, 4);
    if (status != HDF5_SUCCESS) return status;
    
    /* 2. Node type (1 byte) */
    status = hdf5_io_write_u8(io, btree->node_type);
    if (status != HDF5_SUCCESS) return status;
    
    /* 3. Node level (1 byte) */
    status = hdf5_io_write_u8(io, btree->node_level);
    if (status != HDF5_SUCCESS) return status;
    
    /* 4. Entries used (2 bytes) */
    status = hdf5_io_write_u16(io, btree->entries_used);
    if (status != HDF5_SUCCESS) return status;
    
    /* 5. Left sibling address (8 bytes) */
    status = hdf5_io_write_u64(io, btree->left_sibling);
    if (status != HDF5_SUCCESS) return status;
    
    /* 6. Right sibling address (8 bytes) */
    status = hdf5_io_write_u64(io, btree->right_sibling);
    if (status != HDF5_SUCCESS) return status;
    
    /*
     * 7. Keys y Children
     * 
     * El formato es: Key[0], Child[0], Key[1], Child[1], ..., Key[N]
     * donde hay N entries (N children y N+1 keys).
     */
    for (i = 0; i < btree->entries_used; i++) {
        /* Key[i] */
        status = hdf5_io_write_u64(io, btree->entries[i].key);
        if (status != HDF5_SUCCESS) return status;
        
        /* Child[i] */
        status = hdf5_io_write_u64(io, btree->entries[i].child);
        if (status != HDF5_SUCCESS) return status;
    }
    
    /* 8. Key final */
    status = hdf5_io_write_u64(io, btree->final_key);
    if (status != HDF5_SUCCESS) return status;
    
    btree->written = HDF5_TRUE;
    
    return HDF5_SUCCESS;
}

uint64_t hdf5_btree_get_address(const hdf5_btree_state_t* btree)
{
    if (btree == NULL) {
        return HDF5_UNDEFINED_ADDR;
    }
    return btree->address;
}