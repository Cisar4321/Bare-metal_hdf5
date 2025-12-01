/**
 * @file hdf5_object_header.c
 * @brief Implementación de Object Headers HDF5
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#include "hdf5_object_header.h"
#include "hdf5_utils.h"

/*===========================================================================*/
/*                         FUNCIONES INTERNAS                                */
/*===========================================================================*/

/**
 * @brief Obtiene un slot libre para un message
 */
static hdf5_ohdr_message_t* get_free_message(hdf5_ohdr_state_t* ohdr)
{
    uint16_t i;
    
    for (i = 0; i < HDF5_OHDR_MAX_MESSAGES; i++) {
        if (!ohdr->messages[i].used) {
            return &ohdr->messages[i];
        }
    }
    
    return NULL;
}

/**
 * @brief Calcula el tamaño de los datos de un message de dataspace
 */
static uint16_t dataspace_msg_size(uint8_t rank)
{
    /*
     * Dataspace Message v1:
     * - Version: 1 byte
     * - Rank: 1 byte
     * - Flags: 1 byte
     * - Reserved: 5 bytes
     * - Dimensions: rank * 8 bytes
     * 
     * (Sin max_dims para simplificar)
     */
    return 8 + rank * 8;
}

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

hdf5_status_t hdf5_ohdr_init(hdf5_ohdr_state_t* ohdr)
{
    if (ohdr == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    hdf5_memset(ohdr, 0, sizeof(hdf5_ohdr_state_t));
    
    ohdr->address = HDF5_UNDEFINED_ADDR;
    ohdr->version = HDF5_OHDR_VERSION_1;
    ohdr->num_messages = 0;
    ohdr->ref_count = 1;
    ohdr->header_size = 0;
    ohdr->written = HDF5_FALSE;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_symbol_table(hdf5_ohdr_state_t* ohdr,
                                          uint64_t btree_addr,
                                          uint64_t heap_addr)
{
    hdf5_ohdr_message_t* msg;
    
    if (ohdr == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    msg = get_free_message(ohdr);
    if (msg == NULL) {
        return HDF5_ERR_FULL;
    }
    
    /*
     * Symbol Table Message:
     * - B-tree address: 8 bytes
     * - Local heap address: 8 bytes
     * Total: 16 bytes
     */
    msg->type = HDF5_MSG_SYMBOL_TABLE;
    msg->size = 16;
    msg->flags = 0;
    msg->used = HDF5_TRUE;
    
    hdf5_write_u64_le(msg->data, btree_addr);
    hdf5_write_u64_le(msg->data + 8, heap_addr);
    
    ohdr->num_messages++;
    ohdr->header_size += 8 + msg->size;  /* 8 = message header */
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_dataspace(hdf5_ohdr_state_t* ohdr,
                                       uint8_t rank,
                                       const uint64_t* dims,
                                       const uint64_t* max_dims)
{
    hdf5_ohdr_message_t* msg;
    uint8_t* ptr;
    uint8_t i;
    uint8_t flags = 0;
    uint16_t msg_size;
    
    HDF5_UNUSED(max_dims);  /* Simplificamos: no usamos max_dims por ahora */
    
    if (ohdr == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (rank > 0 && dims == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (rank > HDF5_MAX_DIMS) {
        return HDF5_ERR_INVALID_PARAM;
    }
    
    msg = get_free_message(ohdr);
    if (msg == NULL) {
        return HDF5_ERR_FULL;
    }
    
    msg_size = dataspace_msg_size(rank);
    
    if (msg_size > HDF5_OHDR_MAX_MSG_SIZE) {
        return HDF5_ERR_BUFFER_TOO_SMALL;
    }
    
    /*
     * Dataspace Message v1:
     * 
     * Byte 0: Version (1)
     * Byte 1: Rank
     * Byte 2: Flags
     * Byte 3-7: Reserved (0)
     * Byte 8+: Dimensions (rank * 8 bytes)
     */
    msg->type = HDF5_MSG_DATASPACE;
    msg->size = msg_size;
    msg->flags = 0;
    msg->used = HDF5_TRUE;
    
    ptr = msg->data;
    
    /* Version */
    *ptr++ = HDF5_DATASPACE_VERSION_1;
    
    /* Rank */
    *ptr++ = rank;
    
    /* Flags (0 = no max dims present) */
    *ptr++ = flags;
    
    /* Reserved (5 bytes) */
    hdf5_memset(ptr, 0, 5);
    ptr += 5;
    
    /* Dimensions */
    for (i = 0; i < rank; i++) {
        hdf5_write_u64_le(ptr, dims[i]);
        ptr += 8;
    }
    
    ohdr->num_messages++;
    ohdr->header_size += 8 + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_datatype_int(hdf5_ohdr_state_t* ohdr,
                                          uint32_t size,
                                          hdf5_bool_t is_signed)
{
    hdf5_ohdr_message_t* msg;
    uint8_t* ptr;
    uint8_t class_bits;
    
    if (ohdr == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (size != 1 && size != 2 && size != 4 && size != 8) {
        return HDF5_ERR_INVALID_PARAM;
    }
    
    msg = get_free_message(ohdr);
    if (msg == NULL) {
        return HDF5_ERR_FULL;
    }
    
    /*
     * Datatype Message para Fixed-Point (Integer):
     * 
     * Byte 0: Class (0) + Version (1) -> 0x10
     * Byte 1-3: Class bit field
     *   - Bit 0: Byte order (0=LE, 1=BE)
     *   - Bit 3: Signed (0=unsigned, 1=signed)
     * Byte 4-7: Size (4 bytes)
     * Byte 8-9: Bit offset (2 bytes) = 0
     * Byte 10-11: Bit precision (2 bytes) = size * 8
     * 
     * Total: 12 bytes
     */
    msg->type = HDF5_MSG_DATATYPE;
    msg->size = 12;
    msg->flags = 0;
    msg->used = HDF5_TRUE;
    
    ptr = msg->data;
    
    /* Class (0) + Version (1) = 0x10 */
    *ptr++ = (HDF5_DATATYPE_VERSION_1 << 4) | HDF5_DATATYPE_CLASS_FIXED;
    
    /* Class bit field */
    class_bits = HDF5_DTYPE_FP_BYTE_ORDER_LE;  /* Little-endian */
    if (is_signed) {
        class_bits |= HDF5_DTYPE_FP_SIGNED;
    }
    *ptr++ = class_bits;
    *ptr++ = 0;
    *ptr++ = 0;
    
    /* Size */
    hdf5_write_u32_le(ptr, size);
    ptr += 4;
    
    /* Bit offset = 0 */
    hdf5_write_u16_le(ptr, 0);
    ptr += 2;
    
    /* Bit precision = size * 8 */
    hdf5_write_u16_le(ptr, (uint16_t)(size * 8));
    
    ohdr->num_messages++;
    ohdr->header_size += 8 + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_datatype_float(hdf5_ohdr_state_t* ohdr,
                                            uint32_t size)
{
    hdf5_ohdr_message_t* msg;
    uint8_t* ptr;
    uint8_t exp_loc, exp_size, mant_loc, mant_size;
    uint32_t exp_bias;
    
    if (ohdr == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (size != 4 && size != 8) {
        return HDF5_ERR_INVALID_PARAM;
    }
    
    msg = get_free_message(ohdr);
    if (msg == NULL) {
        return HDF5_ERR_FULL;
    }
    
    /*
     * Datatype Message para Floating-Point:
     * 
     * IEEE 754 float (32-bit):
     * - Sign: bit 31
     * - Exponent: bits 23-30 (8 bits), bias 127
     * - Mantissa: bits 0-22 (23 bits)
     * 
     * IEEE 754 double (64-bit):
     * - Sign: bit 63
     * - Exponent: bits 52-62 (11 bits), bias 1023
     * - Mantissa: bits 0-51 (52 bits)
     * 
     * Byte 0: Class (1) + Version (1) -> 0x11
     * Byte 1-3: Class bit field (byte order)
     * Byte 4-7: Size
     * Byte 8-9: Bit offset = 0
     * Byte 10-11: Bit precision = size * 8
     * Byte 12: Exponent location
     * Byte 13: Exponent size
     * Byte 14: Mantissa location
     * Byte 15: Mantissa size
     * Byte 16-19: Exponent bias
     * 
     * Total: 20 bytes
     */
    if (size == 4) {
        /* float */
        exp_loc = 23;
        exp_size = 8;
        mant_loc = 0;
        mant_size = 23;
        exp_bias = 127;
    } else {
        /* double */
        exp_loc = 52;
        exp_size = 11;
        mant_loc = 0;
        mant_size = 52;
        exp_bias = 1023;
    }
    
    msg->type = HDF5_MSG_DATATYPE;
    msg->size = 20;
    msg->flags = 0;
    msg->used = HDF5_TRUE;
    
    ptr = msg->data;
    
    /* Class (1) + Version (1) = 0x11 */
    *ptr++ = (HDF5_DATATYPE_VERSION_1 << 4) | HDF5_DATATYPE_CLASS_FLOAT;
    
    /* Class bit field (little-endian) */
    *ptr++ = HDF5_DTYPE_FL_BYTE_ORDER_LE;
    *ptr++ = 0x20;
    *ptr++ = 0x1F;
    
    /* Size */
    hdf5_write_u32_le(ptr, size);
    ptr += 4;
    
    /* Bit offset = 0 */
    hdf5_write_u16_le(ptr, 0);
    ptr += 2;
    
    /* Bit precision */
    hdf5_write_u16_le(ptr, (uint16_t)(size * 8));
    ptr += 2;
    
    /* Exponent location */
    *ptr++ = exp_loc;
    
    /* Exponent size */
    *ptr++ = exp_size;
    
    /* Mantissa location */
    *ptr++ = mant_loc;
    
    /* Mantissa size */
    *ptr++ = mant_size;
    
    /* Exponent bias */
    hdf5_write_u32_le(ptr, exp_bias);
    
    ohdr->num_messages++;
    ohdr->header_size += 8 + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_fill_value(hdf5_ohdr_state_t* ohdr)
{
    hdf5_ohdr_message_t* msg;
    uint8_t* ptr;
    
    if (ohdr == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    msg = get_free_message(ohdr);
    if (msg == NULL) {
        return HDF5_ERR_FULL;
    }
    
    /*
     * Fill Value Message v2 (simple):
     * 
     * Byte 0: Version (2)
     * Byte 1: Space allocation time (0 = late)
     * Byte 2: Fill value write time (0 = at allocation)
     * Byte 3: Fill value defined (0 = undefined/default)
     * 
     * Total: 4 bytes
     */
    msg->type = HDF5_MSG_FILL_VALUE;
    msg->size = 4;
    msg->flags = 0;
    msg->used = HDF5_TRUE;
    
    ptr = msg->data;
    
    *ptr++ = HDF5_FILL_VERSION_2;
    *ptr++ = HDF5_FILL_ALLOC_LATE;
    *ptr++ = HDF5_FILL_TIME_IFSET;
    *ptr++ = 0;  /* Fill value not defined */
    
    ohdr->num_messages++;
    ohdr->header_size += 8 + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_layout_contiguous(hdf5_ohdr_state_t* ohdr,
                                               uint64_t data_addr,
                                               uint64_t data_size)
{
    hdf5_ohdr_message_t* msg;
    uint8_t* ptr;
    
    if (ohdr == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    msg = get_free_message(ohdr);
    if (msg == NULL) {
        return HDF5_ERR_FULL;
    }
    
    /*
     * Data Layout Message v3 (Contiguous):
     * 
     * Byte 0: Version (3)
     * Byte 1: Layout class (1 = contiguous)
     * Byte 2-9: Address of raw data
     * Byte 10-17: Size of raw data
     * 
     * Total: 18 bytes
     */
    msg->type = HDF5_MSG_LAYOUT;
    msg->size = 18;
    msg->flags = 0;
    msg->used = HDF5_TRUE;
    
    ptr = msg->data;
    
    *ptr++ = HDF5_LAYOUT_VERSION_3;
    *ptr++ = HDF5_LAYOUT_CLASS_CONTIGUOUS;
    
    hdf5_write_u64_le(ptr, data_addr);
    ptr += 8;
    
    hdf5_write_u64_le(ptr, data_size);
    
    ohdr->num_messages++;
    ohdr->header_size += 8 + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_nil(hdf5_ohdr_state_t* ohdr, uint16_t padding_size)
{
    hdf5_ohdr_message_t* msg;
    
    if (ohdr == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    if (padding_size == 0) {
        return HDF5_SUCCESS;
    }
    
    if (padding_size > HDF5_OHDR_MAX_MSG_SIZE) {
        return HDF5_ERR_BUFFER_TOO_SMALL;
    }
    
    msg = get_free_message(ohdr);
    if (msg == NULL) {
        return HDF5_ERR_FULL;
    }
    
    msg->type = HDF5_MSG_NIL;
    msg->size = padding_size;
    msg->flags = 0;
    msg->used = HDF5_TRUE;
    
    hdf5_memset(msg->data, 0, padding_size);
    
    ohdr->num_messages++;
    ohdr->header_size += 8 + msg->size;
    
    return HDF5_SUCCESS;
}

size_t hdf5_ohdr_total_size(const hdf5_ohdr_state_t* ohdr)
{
    if (ohdr == NULL) {
        return 0;
    }
    
    /*
     * Object Header v1:
     * - Prefix: 12 bytes
     * - Messages: variable
     */
    return 12 + ohdr->header_size;
}

hdf5_status_t hdf5_ohdr_write(hdf5_ohdr_state_t* ohdr,
                               hdf5_io_context_t* io)
{
    hdf5_status_t status;
    uint16_t i;
    
    if (ohdr == NULL || io == NULL) {
        return HDF5_ERR_NULL_POINTER;
    }
    
    /*
     * =========================================
     * ESCRIBIR OBJECT HEADER VERSION 1
     * =========================================
     */
    
    /* Alinear a 8 bytes */
    status = hdf5_io_write_padding(io, 8);
    if (status != HDF5_SUCCESS) return status;
    
    /* Guardar dirección */
    ohdr->address = hdf5_io_get_offset(io);
    
    /*
     * Object Header v1 Prefix:
     * Byte 0: Version (1)
     * Byte 1: Reserved
     * Byte 2-3: Number of messages
     * Byte 4-7: Reference count
     * Byte 8-11: Header size (size of all messages)
     */
    
    /* Version */
    status = hdf5_io_write_u8(io, HDF5_OHDR_VERSION_1);
    if (status != HDF5_SUCCESS) return status;
    
    /* Reserved */
    status = hdf5_io_write_u8(io, 0);
    if (status != HDF5_SUCCESS) return status;
    
    /* Number of messages */
    status = hdf5_io_write_u16(io, ohdr->num_messages);
    if (status != HDF5_SUCCESS) return status;
    
    /* Reference count */
    status = hdf5_io_write_u32(io, ohdr->ref_count);
    if (status != HDF5_SUCCESS) return status;
    
    /* Header size */
    status = hdf5_io_write_u32(io, ohdr->header_size);
    if (status != HDF5_SUCCESS) return status;
    
    /*
     * Messages
     * Cada message tiene:
     * - Type: 2 bytes
     * - Size: 2 bytes
     * - Flags: 1 byte
     * - Reserved: 3 bytes
     * - Data: variable
     */
    for (i = 0; i < HDF5_OHDR_MAX_MESSAGES; i++) {
        if (ohdr->messages[i].used) {
            hdf5_ohdr_message_t* msg = &ohdr->messages[i];
            
            /* Type */
            status = hdf5_io_write_u16(io, msg->type);
            if (status != HDF5_SUCCESS) return status;
            
            /* Size */
            status = hdf5_io_write_u16(io, msg->size);
            if (status != HDF5_SUCCESS) return status;
            
            /* Flags */
            status = hdf5_io_write_u8(io, msg->flags);
            if (status != HDF5_SUCCESS) return status;
            
            /* Reserved (3 bytes) */
            status = hdf5_io_write_zeros(io, 3);
            if (status != HDF5_SUCCESS) return status;
            
            /* Data */
            status = hdf5_io_write(io, msg->data, msg->size);
            if (status != HDF5_SUCCESS) return status;
        }
    }
    
    ohdr->written = HDF5_TRUE;
    
    return HDF5_SUCCESS;
}

uint64_t hdf5_ohdr_get_address(const hdf5_ohdr_state_t* ohdr)
{
    if (ohdr == NULL) {
        return HDF5_UNDEFINED_ADDR;
    }
    return ohdr->address;
}