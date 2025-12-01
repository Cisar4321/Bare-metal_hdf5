/**
 * @file hdf5_group.c
 * @brief Implementación de Grupos HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_group.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_group_init(hdf5_group_t* group, 
                               const char* name,
                               hdf5_bool_t is_root)
{
    hdf5_status_t status;
    
    if (group == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    hdf5_memset(group, 0, sizeof(hdf5_group_t));
    
    if (name != NULL) {
        hdf5_strncpy(group->name, name, sizeof(group->name));
    } else {
        group->name[0] = '\0';
    }
    
    group->is_root = is_root;
    group->num_children = 0;
    group->written = HDF5_FALSE;
    
    /* Inicializar componentes */
    status = hdf5_ohdr_init(&group->object_header);
    if (status != HDF5_SUCCESS) return status;
    
    status = hdf5_btree_init_group(&group->btree);
    if (status != HDF5_SUCCESS) return status;
    
    status = hdf5_heap_init(&group->heap, group->heap_buffer, HDF5_GROUP_HEAP_SIZE);
    if (status != HDF5_SUCCESS) return status;
    
    status = hdf5_symtab_node_init(&group->symtab);
    if (status != HDF5_SUCCESS) return status;
    
    /* Reservar string vacío en offset 0 del heap */
    status = hdf5_heap_reserve_empty_string(&group->heap);
    if (status != HDF5_SUCCESS) return status;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_group_add_dataset(hdf5_group_t* group,
                                      const hdf5_dataset_t* dset)
{
    hdf5_status_t status;
    hdf5_group_child_t* child;
    uint64_t name_offset;
    
    if (group == NULL || dset == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (group->num_children >= HDF5_GROUP_MAX_CHILDREN) {
        return HDF5_ERR_FULL;
    }
    
    /* Agregar nombre al heap */
    status = hdf5_heap_add_string(&group->heap, dset->name, &name_offset);
    if (status != HDF5_SUCCESS) return status;
    
    /* Registrar hijo */
    child = &group->children[group->num_children];
    child->type = HDF5_CHILD_DATASET;
    hdf5_strncpy(child->name, dset->name, sizeof(child->name));
    child->name_offset = name_offset;
    child->object_header = hdf5_dataset_get_object_header(dset);
    child->btree_addr = HDF5_UNDEFINED_ADDR;
    child->heap_addr = HDF5_UNDEFINED_ADDR;
    child->used = HDF5_TRUE;
    
    group->num_children++;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_group_add_subgroup(hdf5_group_t* group,
                                       const hdf5_group_t* child_group)
{
    hdf5_status_t status;
    hdf5_group_child_t* child;
    uint64_t name_offset;
    
    if (group == NULL || child_group == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (group->num_children >= HDF5_GROUP_MAX_CHILDREN) {
        return HDF5_ERR_FULL;
    }
    
    /* Agregar nombre al heap */
    status = hdf5_heap_add_string(&group->heap, child_group->name, &name_offset);
    if (status != HDF5_SUCCESS) return status;
    
    /* Registrar hijo */
    child = &group->children[group->num_children];
    child->type = HDF5_CHILD_GROUP;
    hdf5_strncpy(child->name, child_group->name, sizeof(child->name));
    child->name_offset = name_offset;
    child->object_header = hdf5_group_get_object_header(child_group);
    child->btree_addr = hdf5_group_get_btree(child_group);
    child->heap_addr = hdf5_group_get_heap(child_group);
    child->used = HDF5_TRUE;
    
    group->num_children++;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_group_write(hdf5_group_t* group,
                                hdf5_io_context_t* io)
{
    hdf5_status_t status;
    uint16_t i;
    uint64_t max_name_offset = 0;
    
    if (group == NULL || io == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    /*
     * =========================================
     * PASO 1: ESCRIBIR LOCAL HEAP
     * =========================================
     */
    status = hdf5_heap_write(&group->heap, io);
    if (status != HDF5_SUCCESS) return status;
    
    /*
     * =========================================
     * PASO 2: CONSTRUIR Y ESCRIBIR SYMBOL TABLE NODE
     * =========================================
     */
    
    /* Reinicializar symbol table */
    hdf5_symtab_node_init(&group->symtab);
    
    /* Agregar entries para cada hijo */
    for (i = 0; i < group->num_children; i++) {
        hdf5_group_child_t* child = &group->children[i];
        
        if (!child->used) continue;
        
        if (child->type == HDF5_CHILD_DATASET) {
            status = hdf5_symtab_add_dataset(&group->symtab,
                                             child->name_offset,
                                             child->object_header);
        } else if (child->type == HDF5_CHILD_GROUP) {
            status = hdf5_symtab_add_group(&group->symtab,
                                           child->name_offset,
                                           child->object_header,
                                           child->btree_addr,
                                           child->heap_addr);
        }
        
        if (status != HDF5_SUCCESS) return status;
        
        /* Track max name offset para la key final del B-tree */
        if (child->name_offset > max_name_offset) {
            max_name_offset = child->name_offset;
        }
    }
    
    /* Escribir symbol table node */
    status = hdf5_symtab_node_write(&group->symtab, io);
    if (status != HDF5_SUCCESS) return status;
    
    /*
     * =========================================
     * PASO 3: CONSTRUIR Y ESCRIBIR B-TREE
     * =========================================
     * 
     * Para grupos pequeños, el B-tree tiene un solo nodo
     * con una entry que apunta al symbol table node.
     */
    
    /* Reinicializar B-tree */
    hdf5_btree_init_group(&group->btree);
    
    /* 
     * Agregar entry al B-tree
     * La key es el offset del primer nombre en el heap (o 0)
     * El child es la dirección del symbol table node
     */
    status = hdf5_btree_add_entry(&group->btree, 
                                  0,  /* Key: primer nombre (offset 0 = empty) */
                                  hdf5_symtab_node_get_address(&group->symtab));
    if (status != HDF5_SUCCESS) return status;
    
    /* Key final (mayor que cualquier key existente) */
    status = hdf5_btree_set_final_key(&group->btree, max_name_offset + 256);
    if (status != HDF5_SUCCESS) return status;
    
    /* Escribir B-tree */
    status = hdf5_btree_write(&group->btree, io);
    if (status != HDF5_SUCCESS) return status;
    
    /*
     * =========================================
     * PASO 4: CONSTRUIR Y ESCRIBIR OBJECT HEADER
     * =========================================
     */
    
    /* Reinicializar object header */
    hdf5_ohdr_init(&group->object_header);
    
    /* Agregar Symbol Table message */
    status = hdf5_ohdr_add_symbol_table(&group->object_header,
                                        hdf5_btree_get_address(&group->btree),
                                        hdf5_heap_get_address(&group->heap));
    if (status != HDF5_SUCCESS) return status;
    
    /* Escribir object header */
    status = hdf5_ohdr_write(&group->object_header, io);
    if (status != HDF5_SUCCESS) return status;
    
    group->written = HDF5_TRUE;
    
    return HDF5_SUCCESS;
}

uint64_t hdf5_group_get_object_header(const hdf5_group_t* group)
{
    if (group == NULL) {
        return HDF5_UNDEFINED_ADDR;
    }
    return hdf5_ohdr_get_address(&group->object_header);
}

uint64_t hdf5_group_get_btree(const hdf5_group_t* group)
{
    if (group == NULL) {
        return HDF5_UNDEFINED_ADDR;
    }
    return hdf5_btree_get_address(&group->btree);
}

uint64_t hdf5_group_get_heap(const hdf5_group_t* group)
{
    if (group == NULL) {
        return HDF5_UNDEFINED_ADDR;
    }
    return hdf5_heap_get_address(&group->heap);
}