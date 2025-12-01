/**
 * @file hdf5_io.c
 * @brief Implementación de la capa de abstracción de I/O
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_io.h"

/*===========================================================================*/
/*                         FUNCIONES INTERNAS                                */
/*===========================================================================*/

/**
 * @brief Convierte uint16_t a bytes little-endian
 */
static void uint16_to_le(uint16_t value, uint8_t* bytes)
{
    bytes[0] = (uint8_t)(value & 0xFF);
    bytes[1] = (uint8_t)((value >> 8) & 0xFF);
}

/**
 * @brief Convierte uint32_t a bytes little-endian
 */
static void uint32_to_le(uint32_t value, uint8_t* bytes)
{
    bytes[0] = (uint8_t)(value & 0xFF);
    bytes[1] = (uint8_t)((value >> 8) & 0xFF);
    bytes[2] = (uint8_t)((value >> 16) & 0xFF);
    bytes[3] = (uint8_t)((value >> 24) & 0xFF);
}

/**
 * @brief Convierte uint64_t a bytes little-endian
 */
static void uint64_to_le(uint64_t value, uint8_t* bytes)
{
    bytes[0] = (uint8_t)(value & 0xFF);
    bytes[1] = (uint8_t)((value >> 8) & 0xFF);
    bytes[2] = (uint8_t)((value >> 16) & 0xFF);
    bytes[3] = (uint8_t)((value >> 24) & 0xFF);
    bytes[4] = (uint8_t)((value >> 32) & 0xFF);
    bytes[5] = (uint8_t)((value >> 40) & 0xFF);
    bytes[6] = (uint8_t)((value >> 48) & 0xFF);
    bytes[7] = (uint8_t)((value >> 56) & 0xFF);
}

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_io_init(hdf5_io_context_t* ctx)
{
    if (ctx == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    ctx->write_callback = NULL;
    ctx->read_callback = NULL;
    ctx->flush_callback = NULL;
    ctx->current_offset = 0;
    ctx->bytes_written = 0;
    ctx->initialized = HDF5_TRUE;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_io_set_write_callback(hdf5_io_context_t* ctx, hdf5_write_fn write_fn)
{
    if (ctx == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    if (write_fn == NULL) {
        return HDF5_ERR_INVALID_PARAM;
    }
    
    ctx->write_callback = write_fn;
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_io_set_read_callback(hdf5_io_context_t* ctx, hdf5_read_fn read_fn)
{
    if (ctx == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    ctx->read_callback = read_fn;
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_io_set_flush_callback(hdf5_io_context_t* ctx, hdf5_flush_fn flush_fn)
{
    if (ctx == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    ctx->flush_callback = flush_fn;
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_io_write(hdf5_io_context_t* ctx, const void* buffer, size_t size)
{
    int32_t result;
    
    if (ctx == NULL || buffer == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    if (!ctx->initialized || ctx->write_callback == NULL) {
        return HDF5_ERR_INVALID_STATE;
    }
    if (size == 0) {
        return HDF5_SUCCESS;
    }
    
    result = ctx->write_callback(buffer, size, ctx->current_offset);
    if (result < 0 || (size_t)result != size) {
        return HDF5_ERR_WRITE_FAILED;
    }
    
    ctx->current_offset += size;
    ctx->bytes_written += size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_io_write_at(hdf5_io_context_t* ctx, const void* buffer, 
                                size_t size, uint64_t offset)
{
    int32_t result;
    
    if (ctx == NULL || buffer == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    if (!ctx->initialized || ctx->write_callback == NULL) {
        return HDF5_ERR_INVALID_STATE;
    }
    if (size == 0) {
        return HDF5_SUCCESS;
    }
    
    result = ctx->write_callback(buffer, size, offset);
    if (result < 0 || (size_t)result != size) {
        return HDF5_ERR_WRITE_FAILED;
    }
    
    /* Actualizar offset si escribimos más allá de la posición actual */
    if (offset + size > ctx->current_offset) {
        ctx->current_offset = offset + size;
    }
    
    ctx->bytes_written += size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_io_write_padding(hdf5_io_context_t* ctx, size_t alignment)
{
    size_t padding;
    static const uint8_t zeros[16] = {0};
    
    if (ctx == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        /* alignment debe ser potencia de 2 */
        return HDF5_ERR_INVALID_PARAM;
    }
    
    padding = HDF5_ALIGN(ctx->current_offset, alignment) - ctx->current_offset;
    
    while (padding > 0) {
        size_t chunk = (padding > sizeof(zeros)) ? sizeof(zeros) : padding;
        hdf5_status_t status = hdf5_io_write(ctx, zeros, chunk);
        if (status != HDF5_SUCCESS) {
            return status;
        }
        padding -= chunk;
    }
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_io_write_u8(hdf5_io_context_t* ctx, uint8_t value)
{
    return hdf5_io_write(ctx, &value, 1);
}

hdf5_status_t hdf5_io_write_u16(hdf5_io_context_t* ctx, uint16_t value)
{
    uint8_t bytes[2];
    uint16_to_le(value, bytes);
    return hdf5_io_write(ctx, bytes, 2);
}

hdf5_status_t hdf5_io_write_u32(hdf5_io_context_t* ctx, uint32_t value)
{
    uint8_t bytes[4];
    uint32_to_le(value, bytes);
    return hdf5_io_write(ctx, bytes, 4);
}

hdf5_status_t hdf5_io_write_u64(hdf5_io_context_t* ctx, uint64_t value)
{
    uint8_t bytes[8];
    uint64_to_le(value, bytes);
    return hdf5_io_write(ctx, bytes, 8);
}

hdf5_status_t hdf5_io_write_zeros(hdf5_io_context_t* ctx, size_t count)
{
    static const uint8_t zeros[64] = {0};
    
    if (ctx == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    while (count > 0) {
        size_t chunk = (count > sizeof(zeros)) ? sizeof(zeros) : count;
        hdf5_status_t status = hdf5_io_write(ctx, zeros, chunk);
        if (status != HDF5_SUCCESS) {
            return status;
        }
        count -= chunk;
    }
    
    return HDF5_SUCCESS;
}

uint64_t hdf5_io_get_offset(const hdf5_io_context_t* ctx)
{
    if (ctx == NULL) {
        return 0;
    }
    return ctx->current_offset;
}

hdf5_status_t hdf5_io_set_offset(hdf5_io_context_t* ctx, uint64_t offset)
{
    if (ctx == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    ctx->current_offset = offset;
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_io_skip(hdf5_io_context_t* ctx, size_t bytes)
{
    if (ctx == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    ctx->current_offset += bytes;
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_io_flush(hdf5_io_context_t* ctx)
{
    if (ctx == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (ctx->flush_callback != NULL) {
        int32_t result = ctx->flush_callback();
        if (result < 0) {
            return HDF5_ERR_WRITE_FAILED;
        }
    }
    
    return HDF5_SUCCESS;
}

uint64_t hdf5_io_get_bytes_written(const hdf5_io_context_t* ctx)
{
    if (ctx == NULL) {
        return 0;
    }
    return ctx->bytes_written;
}