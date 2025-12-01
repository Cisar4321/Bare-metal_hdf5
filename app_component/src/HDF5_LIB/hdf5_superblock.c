/**
 * @file hdf5_superblock.c
 * @brief Implementación del Superblock HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_superblock.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         CONSTANTES LOCALES                                */
/*===========================================================================*/

/* Signature del archivo HDF5 */
static const uint8_t HDF5_FILE_SIGNATURE[8] = {
    HDF5_SIGNATURE_0, HDF5_SIGNATURE_1, HDF5_SIGNATURE_2, HDF5_SIGNATURE_3,
    HDF5_SIGNATURE_4, HDF5_SIGNATURE_5, HDF5_SIGNATURE_6, HDF5_SIGNATURE_7
};

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_superblock_config_init(hdf5_superblock_config_t* config)
{
    if (config == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    /* Valores por defecto para máxima compatibilidad */
    config->group_leaf_k = HDF5_BTREE_K_GROUP_LEAF;
    config->group_internal_k = HDF5_BTREE_K_GROUP_INTERNAL;
    config->sizeof_offset = HDF5_SIZEOF_OFFSET;
    config->sizeof_length = HDF5_SIZEOF_LENGTH;
    config->base_address = 0;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_superblock_init(hdf5_superblock_state_t* state, 
                                    const hdf5_superblock_config_t* config)
{
    if (state == NULL || config == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    hdf5_memcpy(&state->config, config, sizeof(hdf5_superblock_config_t));
    
    state->superblock_address = 0;
    state->eof_address = 0;
    state->root_group_btree = HDF5_UNDEFINED_ADDR;
    state->root_group_heap = HDF5_UNDEFINED_ADDR;
    state->root_group_object = HDF5_UNDEFINED_ADDR;
    state->written = HDF5_FALSE;
    
    return HDF5_SUCCESS;
}

size_t hdf5_superblock_v0_size(uint8_t sizeof_offset)
{
    /*
     * Superblock v0 layout:
     * 
     * Offset  Size   Description
     * ------  ----   -----------
     * 0       8      Signature
     * 8       1      Superblock version (0)
     * 9       1      Free-space storage version (0)
     * 10      1      Root group symbol table entry version (0)
     * 11      1      Reserved
     * 12      1      Shared header message format version (0)
     * 13      1      Size of offsets
     * 14      1      Size of lengths
     * 15      1      Reserved
     * 16      2      Group leaf node K
     * 18      2      Group internal node K
     * 20      4      File consistency flags
     * 24      O      Base address (O = sizeof_offset)
     * 24+O    O      Address of free-space info
     * 24+2O   O      End of file address
     * 24+3O   O      Driver info block address
     * 24+4O   ...    Root group symbol table entry
     *
     * Symbol Table Entry:
     * - Link name offset: O bytes
     * - Object header address: O bytes
     * - Cache type: 4 bytes
     * - Reserved: 4 bytes
     * - Scratch pad: 16 bytes
     * Total: 2*O + 24 bytes
     */
    
    size_t fixed_part = 24;  /* Hasta file consistency flags inclusive */
    size_t addr_part = sizeof_offset * 4;  /* 4 direcciones */
    size_t symbol_entry = sizeof_offset * 2 + 24;  /* Symbol table entry */
    
    return fixed_part + addr_part + symbol_entry;
}

hdf5_status_t hdf5_write_signature(hdf5_io_context_t* io)
{
    if (io == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    return hdf5_io_write(io, HDF5_FILE_SIGNATURE, 8);
}

hdf5_status_t hdf5_superblock_write(hdf5_superblock_state_t* state,
                                     hdf5_io_context_t* io)
{
    hdf5_status_t status;
    uint64_t superblock_start;
    
    if (state == NULL || io == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    /* Verificar que tenemos las direcciones del root group */
    if (!hdf5_addr_valid(state->root_group_btree) ||
        !hdf5_addr_valid(state->root_group_heap)) {
        return HDF5_ERR_INVALID_STATE;
    }
    
    /* El superblock va al offset 0 */
    superblock_start = 0;
    status = hdf5_io_set_offset(io, superblock_start);
    if (status != HDF5_SUCCESS) return status;
    
    state->superblock_address = superblock_start;
    
    /* 
     * =========================================
     * ESCRIBIR SUPERBLOCK VERSION 0
     * =========================================
     */
    
    /* 1. Signature (8 bytes) */
    status = hdf5_io_write(io, HDF5_FILE_SIGNATURE, 8);
    if (status != HDF5_SUCCESS) return status;
    
    /* 2. Superblock version (1 byte) - version 0 */
    status = hdf5_io_write_u8(io, HDF5_SUPERBLOCK_VERSION_0);
    if (status != HDF5_SUCCESS) return status;
    
    /* 3. Free-space storage version (1 byte) */
    status = hdf5_io_write_u8(io, HDF5_FREESPACE_VERSION);
    if (status != HDF5_SUCCESS) return status;
    
    /* 4. Root group symbol table entry version (1 byte) */
    status = hdf5_io_write_u8(io, HDF5_SYMBOL_TABLE_VERSION);
    if (status != HDF5_SUCCESS) return status;
    
    /* 5. Reserved (1 byte) */
    status = hdf5_io_write_u8(io, 0);
    if (status != HDF5_SUCCESS) return status;
    
    /* 6. Shared header message format version (1 byte) */
    status = hdf5_io_write_u8(io, HDF5_SHARED_HEADER_VERSION);
    if (status != HDF5_SUCCESS) return status;
    
    /* 7. Size of offsets (1 byte) */
    status = hdf5_io_write_u8(io, state->config.sizeof_offset);
    if (status != HDF5_SUCCESS) return status;
    
    /* 8. Size of lengths (1 byte) */
    status = hdf5_io_write_u8(io, state->config.sizeof_length);
    if (status != HDF5_SUCCESS) return status;
    
    /* 9. Reserved (1 byte) */
    status = hdf5_io_write_u8(io, 0);
    if (status != HDF5_SUCCESS) return status;
    
    /* 10. Group leaf node K (2 bytes) */
    status = hdf5_io_write_u16(io, state->config.group_leaf_k);
    if (status != HDF5_SUCCESS) return status;
    
    /* 11. Group internal node K (2 bytes) */
    status = hdf5_io_write_u16(io, state->config.group_internal_k);
    if (status != HDF5_SUCCESS) return status;
    
    /* 12. File consistency flags (4 bytes) */
    /* 0 = file is consistent and closed properly */
    status = hdf5_io_write_u32(io, 0);
    if (status != HDF5_SUCCESS) return status;
    
    /* 
     * Ahora vienen las direcciones de tamaño variable.
     * Usamos 8 bytes (sizeof_offset = 8).
     */
    
    /* 13. Base address */
    status = hdf5_io_write_u64(io, state->config.base_address);
    if (status != HDF5_SUCCESS) return status;
    
    /* 14. Address of free-space info (undefined = no free space manager) */
    status = hdf5_io_write_u64(io, HDF5_UNDEFINED_ADDR);
    if (status != HDF5_SUCCESS) return status;
    
    /* 15. End of file address (será actualizado al cerrar) */
    status = hdf5_io_write_u64(io, state->eof_address);
    if (status != HDF5_SUCCESS) return status;
    
    /* 16. Driver info block address (undefined = no driver info) */
    status = hdf5_io_write_u64(io, HDF5_UNDEFINED_ADDR);
    if (status != HDF5_SUCCESS) return status;
    
    /* 
     * =========================================
     * ROOT GROUP SYMBOL TABLE ENTRY
     * =========================================
     * 
     * Esta entrada apunta al root group del archivo.
     */
    
    /* 17. Link name offset (0 = empty string at start of root heap) */
    status = hdf5_io_write_u64(io, 0);
    if (status != HDF5_SUCCESS) return status;
    
    /* 18. Object header address (root group object header) */
    status = hdf5_io_write_u64(io, state->root_group_object);
    if (status != HDF5_SUCCESS) return status;
    
    /* 19. Cache type (1 = group) */
    status = hdf5_io_write_u32(io, HDF5_SYMTAB_CACHE_GROUP);
    if (status != HDF5_SUCCESS) return status;
    
    /* 20. Reserved */
    status = hdf5_io_write_u32(io, 0);
    if (status != HDF5_SUCCESS) return status;
    
    /* 
     * 21. Scratch pad (16 bytes)
     * Para cache type 1 (group), contiene:
     * - B-tree address (8 bytes)
     * - Local heap address (8 bytes)
     */
    status = hdf5_io_write_u64(io, state->root_group_btree);
    if (status != HDF5_SUCCESS) return status;
    
    status = hdf5_io_write_u64(io, state->root_group_heap);
    if (status != HDF5_SUCCESS) return status;
    
    state->written = HDF5_TRUE;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_superblock_update_eof(hdf5_superblock_state_t* state,
                                          hdf5_io_context_t* io,
                                          uint64_t eof)
{
    hdf5_status_t status;
    uint64_t eof_offset;
    uint64_t current_pos;
    
    if (state == NULL || io == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (!state->written) {
        return HDF5_ERR_INVALID_STATE;
    }
    
    state->eof_address = eof;
    
    /* 
     * Calcular offset del campo EOF en el superblock.
     * 
     * Offset del EOF address:
     * - 8 (signature)
     * - 8 (version fields)
     * - 4 (K values)
     * - 4 (consistency flags)
     * - 8 (base address)
     * - 8 (free-space address)
     * = 40 bytes
     */
    eof_offset = state->superblock_address + 24 + 8 + 8;  /* 40 bytes */
    
    /* Guardar posición actual */
    current_pos = hdf5_io_get_offset(io);
    
    /* Escribir nuevo EOF */
    status = hdf5_io_write_at(io, &eof, 8, eof_offset);
    if (status != HDF5_SUCCESS) {
        return status;
    }
    
    /* Restaurar posición */
    hdf5_io_set_offset(io, current_pos);
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_superblock_set_root_group(hdf5_superblock_state_t* state,
                                              uint64_t btree_addr,
                                              uint64_t heap_addr,
                                              uint64_t object_header_addr) {
    if (state == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    state->root_group_btree = btree_addr;
    state->root_group_heap = heap_addr;
    state->root_group_object = object_header_addr;  
    
    return HDF5_SUCCESS;
}