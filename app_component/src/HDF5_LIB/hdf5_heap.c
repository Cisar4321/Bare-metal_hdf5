/**
 * @file hdf5_heap.c
 * @brief Implementación del Local Heap HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_heap.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         CONSTANTES LOCALES                                */
/*===========================================================================*/

/* Signature del Local Heap */
static const uint8_t HEAP_SIGNATURE[4] = {
    HDF5_HEAP_SIGNATURE_0, HDF5_HEAP_SIGNATURE_1,
    HDF5_HEAP_SIGNATURE_2, HDF5_HEAP_SIGNATURE_3
};

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_heap_init(hdf5_heap_state_t* heap,
                              uint8_t* data_buffer,
                              size_t buffer_size)
{
    if (heap == NULL || data_buffer == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (buffer_size < HDF5_HEAP_MIN_SIZE) {
        return HDF5_ERR_BUFFER_TOO_SMALL;
    }
    
    hdf5_memset(heap, 0, sizeof(hdf5_heap_state_t));
    
    heap->header_address = HDF5_UNDEFINED_ADDR;
    heap->data_address = HDF5_UNDEFINED_ADDR;
    heap->data_size = HDF5_ALIGN8(buffer_size);
    heap->used_size = 0;
    heap->free_list_offset = HDF5_UNDEFINED_ADDR;  /* 0xFFFF... = no free list */
    
    heap->data_buffer = data_buffer;
    heap->buffer_capacity = buffer_size;
    
    heap->num_strings = 0;
    heap->written = HDF5_FALSE;
    
    /* Inicializar buffer a cero */
    hdf5_memset(data_buffer, 0, buffer_size);
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_heap_reserve_empty_string(hdf5_heap_state_t* heap)
{
    if (heap == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (heap->num_strings > 0) {
        /* Ya hay strings, no podemos reservar el offset 0 */
        return HDF5_ERR_INVALID_STATE;
    }
    
    if (heap->buffer_capacity < 1) {
        return HDF5_ERR_BUFFER_TOO_SMALL;
    }
    
    /* El string vacío es solo un byte null en offset 0 */
    heap->data_buffer[0] = '\0';
    
    heap->strings[0].offset = 0;
    heap->strings[0].length = 1;
    heap->strings[0].used = HDF5_TRUE;
    
    heap->num_strings = 1;
    heap->used_size = 1;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_heap_add_string(hdf5_heap_state_t* heap,
                                    const char* str,
                                    uint64_t* offset)
{
    size_t str_len;
    uint64_t new_offset;
    
    if (heap == NULL || str == NULL || offset == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (heap->num_strings >= HDF5_HEAP_MAX_STRINGS) {
        return HDF5_ERR_FULL;
    }
    
    /* Calcular longitud incluyendo null terminator */
    str_len = hdf5_strlen(str) + 1;
    
    /* Verificar espacio disponible */
    new_offset = heap->used_size;
    if (new_offset + str_len > heap->buffer_capacity) {
        return HDF5_ERR_BUFFER_TOO_SMALL;
    }
    
    /* Copiar string al buffer */
    hdf5_memcpy(heap->data_buffer + new_offset, str, str_len);
    
    /* Registrar el string */
    heap->strings[heap->num_strings].offset = new_offset;
    heap->strings[heap->num_strings].length = (uint16_t)str_len;
    heap->strings[heap->num_strings].used = HDF5_TRUE;
    
    heap->num_strings++;
    heap->used_size = new_offset + str_len;
    
    *offset = new_offset;
    
    return HDF5_SUCCESS;
}

size_t hdf5_heap_header_size(void)
{
    /*
     * Local Heap Header (con offsets de 8 bytes):
     * 
     * Offset  Size  Description
     * ------  ----  -----------
     * 0       4     Signature ("HEAP")
     * 4       1     Version (0)
     * 5       3     Reserved
     * 8       8     Data segment size
     * 16      8     Offset to head of free list
     * 24      8     Address of data segment
     * 
     * Total: 32 bytes
     */
    return 32;
}

size_t hdf5_heap_data_size(const hdf5_heap_state_t* heap)
{
    if (heap == NULL) {
        return 0;
    }
    
    /* El tamaño debe estar alineado a 8 bytes */
    /* Usamos al menos el mínimo, o el tamaño usado alineado */
    size_t min_size = HDF5_ALIGN8(heap->used_size);
    if (min_size < HDF5_HEAP_MIN_SIZE) {
        min_size = HDF5_HEAP_MIN_SIZE;
    }
    return min_size;
}

hdf5_status_t hdf5_heap_write(hdf5_heap_state_t* heap,
                               hdf5_io_context_t* io)
{
    hdf5_status_t status;
    uint64_t data_segment_size;
    uint64_t free_list_offset;
    
    if (heap == NULL || io == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    /*
     * =========================================
     * ESCRIBIR LOCAL HEAP HEADER
     * =========================================
     */
    
    /* Alinear a 8 bytes antes de escribir */
    status = hdf5_io_write_padding(io, 8);
    if (status != HDF5_SUCCESS) return status;
    
    /* Guardar dirección del header */
    heap->header_address = hdf5_io_get_offset(io);
    
    /* 1. Signature (4 bytes) - "HEAP" */
    status = hdf5_io_write(io, HEAP_SIGNATURE, 4);
    if (status != HDF5_SUCCESS) return status;
    
    /* 2. Version (1 byte) */
    status = hdf5_io_write_u8(io, HDF5_HEAP_VERSION);
    if (status != HDF5_SUCCESS) return status;
    
    /* 3. Reserved (3 bytes) */
    status = hdf5_io_write_zeros(io, 3);
    if (status != HDF5_SUCCESS) return status;
    
    /* 4. Data segment size (8 bytes) */
    data_segment_size = hdf5_heap_data_size(heap);
    status = hdf5_io_write_u64(io, data_segment_size);
    if (status != HDF5_SUCCESS) return status;
    
    /* 5. Offset to head of free list (8 bytes) */
    /* 
     * Si hay espacio libre, creamos una entrada de free list.
     * El free list entry está al final de los datos usados.
     * 
     * Free list entry format:
     * - Offset to next free block (8 bytes) - UNDEFINED si es el último
     * - Size of this free block (8 bytes)
     */
    if (data_segment_size > heap->used_size && 
        data_segment_size - heap->used_size >= 16) {
        /* Hay suficiente espacio para una entrada de free list */
        free_list_offset = heap->used_size;
        
        /* Escribir free list entry en el buffer */
        hdf5_write_u64_le(heap->data_buffer + free_list_offset, 
                          (uint64_t)HDF5_UNDEFINED_ADDR);  /* next = none */
        hdf5_write_u64_le(heap->data_buffer + free_list_offset + 8,
                          data_segment_size - heap->used_size);  /* size */
    } else {
        /* No hay espacio libre o es muy pequeño */
        free_list_offset = (uint64_t)HDF5_UNDEFINED_ADDR;
    }
    
    heap->free_list_offset = free_list_offset;
    status = hdf5_io_write_u64(io, free_list_offset);
    if (status != HDF5_SUCCESS) return status;
    
    /* 6. Address of data segment (8 bytes) */
    /* El data segment viene justo después del header */
    heap->data_address = heap->header_address + hdf5_heap_header_size();
    status = hdf5_io_write_u64(io, heap->data_address);
    if (status != HDF5_SUCCESS) return status;
    
    /*
     * =========================================
     * ESCRIBIR DATA SEGMENT
     * =========================================
     */
    
    /* El data segment debe ir justo después del header (ya lo calculamos) */
    /* Pero verificamos que estamos en la posición correcta */
    if (hdf5_io_get_offset(io) != heap->data_address) {
        return HDF5_ERR_INVALID_STATE;
    }
    
    /* Escribir el data segment completo */
    status = hdf5_io_write(io, heap->data_buffer, data_segment_size);
    if (status != HDF5_SUCCESS) return status;
    
    heap->data_size = data_segment_size;
    heap->written = HDF5_TRUE;
    
    return HDF5_SUCCESS;
}

uint64_t hdf5_heap_get_address(const hdf5_heap_state_t* heap)
{
    if (heap == NULL) {
        return HDF5_UNDEFINED_ADDR;
    }
    return heap->header_address;
}

hdf5_status_t hdf5_heap_find_string(const hdf5_heap_state_t* heap,
                                     const char* str,
                                     uint64_t* offset)
{
    uint16_t i;
    
    if (heap == NULL || str == NULL || offset == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    for (i = 0; i < heap->num_strings; i++) {
        if (heap->strings[i].used) {
            const char* heap_str = (const char*)(heap->data_buffer + heap->strings[i].offset);
            if (hdf5_strcmp(str, heap_str) == 0) {
                *offset = heap->strings[i].offset;
                return HDF5_SUCCESS;
            }
        }
    }
    
    return HDF5_ERR_NOT_FOUND;
}