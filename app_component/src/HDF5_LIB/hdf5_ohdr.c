/**
 * @file hdf5_ohdr.c
 * @brief Implementación del Object Header v1
 * 
 * Formato del Object Header v1:
 * 
 * PREFIX (12 bytes):
 *   Offset 0:  Version (1 byte)
 *   Offset 1:  Reserved (1 byte)
 *   Offset 2:  Number of messages (2 bytes)
 *   Offset 4:  Reference count (4 bytes)
 *   Offset 8:  Header size (4 bytes) - tamaño de todos los mensajes
 * 
 * MESSAGES (variable):
 *   Cada mensaje tiene:
 *   - Type (2 bytes)
 *   - Size (2 bytes)
 *   - Flags (1 byte)
 *   - Reserved (3 bytes)
 *   - Data (variable)
 */

#include "hdf5_ohdr.h"
#include "hdf5_utils.h"

void hdf5_ohdr_init(hdf5_ohdr_t* ohdr)
{
    hdf5_memset(ohdr, 0, sizeof(hdf5_ohdr_t));
    ohdr->address = HDF5_UNDEFINED_ADDR;
    ohdr->ref_count = 1;
}

static hdf5_ohdr_msg_t* get_free_msg(hdf5_ohdr_t* ohdr)
{
    if (ohdr->num_messages >= 8) {
        return NULL;
    }
    return &ohdr->messages[ohdr->num_messages++];
}

hdf5_status_t hdf5_ohdr_add_symbol_table(hdf5_ohdr_t* ohdr,
                                          hdf5_u64_t btree_addr,
                                          hdf5_u64_t heap_addr)
{
    hdf5_ohdr_msg_t* msg = get_free_msg(ohdr);
    if (!msg) return HDF5_ERR_BUFFER_FULL;
    
    /*
     * Symbol Table Message (16 bytes):
     *   B-tree address (8 bytes)
     *   Heap address (8 bytes)
     */
    msg->type = HDF5_MSG_SYMBOL_TABLE;
    msg->size = 16;
    msg->flags = 0;
    
    hdf5_write_u64_le(&msg->data[0], btree_addr);
    hdf5_write_u64_le(&msg->data[8], heap_addr);
    
    ohdr->header_size += HDF5_OHDR_MSG_HEADER_SIZE + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_dataspace(hdf5_ohdr_t* ohdr,
                                       const hdf5_dataspace_t* ds)
{
    hdf5_ohdr_msg_t* msg = get_free_msg(ohdr);
    hdf5_u8_t* p;
    hdf5_u8_t i;
    
    if (!msg) return HDF5_ERR_BUFFER_FULL;
    
    /*
     * Dataspace Message v1:
     *   Version (1 byte)
     *   Rank (1 byte)
     *   Flags (1 byte) - 0x01 if max dims present, 0x02 if permutation
     *   Reserved (5 bytes)
     *   Dimensions (rank * 8 bytes)
     *   Max Dimensions (rank * 8 bytes) - if flag 0x01
     * 
     * Tamaño: 8 + rank*8 + rank*8 = 8 + rank*16 (con max dims)
     *         8 + rank*8 (sin max dims)
     * 
     * Para simplificar, incluimos max dims siempre.
     */
    msg->type = HDF5_MSG_DATASPACE;
    msg->size = 8 + ds->rank * 16;  /* Con max dims */
    msg->flags = 0;
    
    p = msg->data;
    
    /* Version */
    *p++ = HDF5_DATASPACE_VERSION_1;
    
    /* Rank */
    *p++ = ds->rank;
    
    /* Flags - incluimos max dims */
    *p++ = HDF5_DATASPACE_FLAG_MAXDIMS;
    
    /* Reserved (5 bytes) */
    hdf5_memset(p, 0, 5);
    p += 5;
    
    /* Dimensions */
    for (i = 0; i < ds->rank; i++) {
        hdf5_write_u64_le(p, ds->dims[i]);
        p += 8;
    }
    
    /* Max dimensions (iguales a dims para datasets fijos) */
    for (i = 0; i < ds->rank; i++) {
        hdf5_write_u64_le(p, ds->dims[i]);
        p += 8;
    }
    
    ohdr->header_size += HDF5_OHDR_MSG_HEADER_SIZE + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_datatype_int(hdf5_ohdr_t* ohdr,
                                          hdf5_u32_t size,
                                          hdf5_bool_t is_signed)
{
    hdf5_ohdr_msg_t* msg = get_free_msg(ohdr);
    hdf5_u8_t* p;
    hdf5_u8_t class_bits;
    
    if (!msg) return HDF5_ERR_BUFFER_FULL;
    
    /*
     * Datatype Message para Fixed-Point (16 bytes):
     *   Byte 0: Class (0) + Version (1) = 0x10
     *   Bytes 1-3: Class bits
     *     Bit 0: Byte order (0=LE)
     *     Bit 3: Signed (0=unsigned, 1=signed)
     *   Bytes 4-7: Size
     *   Bytes 8-9: Bit offset = 0
     *   Bytes 10-11: Bit precision = size * 8
     *   Bytes 12-15: Padding
     */
    msg->type = HDF5_MSG_DATATYPE;
    msg->size = 16;
    msg->flags = 1;  /* Marca como "must understand" */
    
    p = msg->data;
    
    /* Class + Version */
    *p++ = (HDF5_DATATYPE_VERSION_1 << 4) | HDF5_DTYPE_CLASS_FIXED_POINT;
    
    /* Class bits */
    class_bits = HDF5_BYTE_ORDER_LE;
    if (is_signed) {
        class_bits |= 0x08;  /* Bit 3 = signed */
    }
    *p++ = class_bits;
    *p++ = 0;
    *p++ = 0;
    
    /* Size */
    hdf5_write_u32_le(p, size);
    p += 4;
    
    /* Bit offset */
    hdf5_write_u16_le(p, 0);
    p += 2;
    
    /* Bit precision */
    hdf5_write_u16_le(p, size * 8);
    p += 2;
    
    /* Padding */
    hdf5_memset(p, 0, 4);
    
    ohdr->header_size += HDF5_OHDR_MSG_HEADER_SIZE + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_datatype_float(hdf5_ohdr_t* ohdr,
                                            hdf5_u32_t size)
{
    hdf5_ohdr_msg_t* msg = get_free_msg(ohdr);
    hdf5_u8_t* p;
    hdf5_u8_t sign_loc, exp_loc, exp_size, mant_loc, mant_size;
    hdf5_u32_t exp_bias;
    
    if (!msg) return HDF5_ERR_BUFFER_FULL;
    
    /*
     * Datatype Message para Floating-Point (24 bytes):
     *   Byte 0: Class (1) + Version (1) = 0x11
     *   Bytes 1-3: Class bits
     *     Byte 1: Bits 0-7
     *       Bit 0: Byte order (0=LE)
     *       Bits 4-7: Mantissa norm (2 = IEEE)
     *     Byte 2: Sign location low byte
     *     Byte 3: Sign location high byte
     *   Bytes 4-7: Size
     *   Bytes 8-9: Bit offset = 0
     *   Bytes 10-11: Bit precision = size * 8
     *   Byte 12: Exponent location
     *   Byte 13: Exponent size
     *   Byte 14: Mantissa location
     *   Byte 15: Mantissa size
     *   Bytes 16-19: Exponent bias
     *   Bytes 20-23: Padding
     */
    
    if (size == 4) {
        /* float32 IEEE 754 */
        sign_loc = 31;
        exp_loc = 23;
        exp_size = 8;
        mant_loc = 0;
        mant_size = 23;
        exp_bias = 127;
    } else {
        /* float64 IEEE 754 */
        sign_loc = 63;
        exp_loc = 52;
        exp_size = 11;
        mant_loc = 0;
        mant_size = 52;
        exp_bias = 1023;
    }
    
    msg->type = HDF5_MSG_DATATYPE;
    msg->size = 24;
    msg->flags = 1;  /* Must understand */
    
    p = msg->data;
    
    /* Class + Version = 0x11 */
    *p++ = (HDF5_DATATYPE_VERSION_1 << 4) | HDF5_DTYPE_CLASS_FLOATING_POINT;
    
    /* Class bits:
     * Byte 1: 0x20 (LE + mantissa norm = 2)
     * Byte 2: sign_loc
     * Byte 3: 0x00
     */
    *p++ = 0x20;      /* LE + mantissa norm = 2 (IEEE always set) */
    *p++ = sign_loc;  /* Sign location */
    *p++ = 0x00;
    
    /* Size */
    hdf5_write_u32_le(p, size);
    p += 4;
    
    /* Bit offset */
    hdf5_write_u16_le(p, 0);
    p += 2;
    
    /* Bit precision */
    hdf5_write_u16_le(p, size * 8);
    p += 2;
    
    /* Exponent location */
    *p++ = exp_loc;
    
    /* Exponent size */
    *p++ = exp_size;
    
    /* Mantissa location */
    *p++ = mant_loc;
    
    /* Mantissa size */
    *p++ = mant_size;
    
    /* Exponent bias */
    hdf5_write_u32_le(p, exp_bias);
    p += 4;
    
    /* Padding */
    hdf5_memset(p, 0, 4);
    
    ohdr->header_size += HDF5_OHDR_MSG_HEADER_SIZE + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_fill_value(hdf5_ohdr_t* ohdr)
{
    hdf5_ohdr_msg_t* msg = get_free_msg(ohdr);
    hdf5_u8_t* p;
    
    if (!msg) return HDF5_ERR_BUFFER_FULL;
    
    /*
     * Fill Value Message v2 (8 bytes):
     *   Version (1 byte) = 2
     *   Space allocation time (1 byte) = 2 (late)
     *   Fill value write time (1 byte) = 2 (if set)
     *   Fill value defined (1 byte) = 1
     *   Padding (4 bytes)
     */
    msg->type = HDF5_MSG_FILL_VALUE;
    msg->size = 8;
    msg->flags = 1;  /* Must understand */
    
    p = msg->data;
    
    *p++ = HDF5_FILL_VERSION_2;
    *p++ = 2;  /* Late allocation */
    *p++ = 2;  /* Write if set */
    *p++ = 1;  /* Fill value defined */
    
    /* Padding */
    hdf5_memset(p, 0, 4);
    
    ohdr->header_size += HDF5_OHDR_MSG_HEADER_SIZE + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_add_layout_contiguous(hdf5_ohdr_t* ohdr,
                                               hdf5_u64_t data_addr,
                                               hdf5_u64_t data_size)
{
    hdf5_ohdr_msg_t* msg = get_free_msg(ohdr);
    hdf5_u8_t* p;
    
    if (!msg) return HDF5_ERR_BUFFER_FULL;
    
    /*
     * Data Layout Message v3 (24 bytes):
     *   Version (1 byte) = 3
     *   Layout class (1 byte) = 1 (contiguous)
     *   Address (8 bytes)
     *   Size (8 bytes)
     *   Padding (6 bytes)
     */
    msg->type = HDF5_MSG_DATA_LAYOUT;
    msg->size = 24;
    msg->flags = 0;
    
    p = msg->data;
    
    *p++ = HDF5_LAYOUT_VERSION_3;
    *p++ = HDF5_LAYOUT_CONTIGUOUS;
    
    hdf5_write_u64_le(p, data_addr);
    p += 8;
    
    hdf5_write_u64_le(p, data_size);
    p += 8;
    
    /* Padding */
    hdf5_memset(p, 0, 6);
    
    ohdr->header_size += HDF5_OHDR_MSG_HEADER_SIZE + msg->size;
    
    return HDF5_SUCCESS;
}

hdf5_status_t hdf5_ohdr_write(hdf5_ohdr_t* ohdr, hdf5_io_t* io,
                               hdf5_size_t total_size)
{
    hdf5_status_t status;
    hdf5_u8_t buf[8];
    hdf5_u16_t i;
    hdf5_size_t written;
    
    /* Alinear a 8 bytes */
    status = hdf5_io_align(io, 8);
    if (status != HDF5_SUCCESS) return status;
    
    /* Guardar dirección */
    ohdr->address = hdf5_io_tell(io);
    
    /*
     * =========================================
     * ESCRIBIR PREFIX (12 bytes)
     * =========================================
     */
    
    /* Version */
    buf[0] = HDF5_OHDR_VERSION_1;
    status = hdf5_io_write(io, buf, 1);
    if (status != HDF5_SUCCESS) return status;
    
    /* Reserved */
    buf[0] = 0;
    status = hdf5_io_write(io, buf, 1);
    if (status != HDF5_SUCCESS) return status;
    
    /* Number of messages */
    hdf5_write_u16_le(buf, ohdr->num_messages);
    status = hdf5_io_write(io, buf, 2);
    if (status != HDF5_SUCCESS) return status;
    
    /* Reference count */
    hdf5_write_u32_le(buf, ohdr->ref_count);
    status = hdf5_io_write(io, buf, 4);
    if (status != HDF5_SUCCESS) return status;
    
    /* Header size */
    hdf5_write_u32_le(buf, ohdr->header_size);
    status = hdf5_io_write(io, buf, 4);
    if (status != HDF5_SUCCESS) return status;
    
    /*
     * =========================================
     * PADDING DESPUÉS DEL PREFIX
     * =========================================
     * Los mensajes deben empezar alineados a 8 bytes.
     * El prefix tiene 12 bytes, así que necesitamos 4 bytes de padding.
     */
    status = hdf5_io_write_zeros(io, 4);
    if (status != HDF5_SUCCESS) return status;
    
    written = 16;  /* 12 prefix + 4 padding */
    
    /*
     * =========================================
     * ESCRIBIR MESSAGES
     * =========================================
     */
    
    for (i = 0; i < ohdr->num_messages; i++) {
        hdf5_ohdr_msg_t* msg = &ohdr->messages[i];
        
        /* Type */
        hdf5_write_u16_le(buf, msg->type);
        status = hdf5_io_write(io, buf, 2);
        if (status != HDF5_SUCCESS) return status;
        
        /* Size */
        hdf5_write_u16_le(buf, msg->size);
        status = hdf5_io_write(io, buf, 2);
        if (status != HDF5_SUCCESS) return status;
        
        /* Flags */
        buf[0] = msg->flags;
        status = hdf5_io_write(io, buf, 1);
        if (status != HDF5_SUCCESS) return status;
        
        /* Reserved (3 bytes) */
        status = hdf5_io_write_zeros(io, 3);
        if (status != HDF5_SUCCESS) return status;
        
        /* Data */
        status = hdf5_io_write(io, msg->data, msg->size);
        if (status != HDF5_SUCCESS) return status;
        
        written += HDF5_OHDR_MSG_HEADER_SIZE + msg->size;
    }
    
    /*
     * =========================================
     * PADDING
     * =========================================
     */
    
    if (total_size > written) {
        status = hdf5_io_write_zeros(io, total_size - written);
        if (status != HDF5_SUCCESS) return status;
    }
    
    return HDF5_SUCCESS;
}

hdf5_u64_t hdf5_ohdr_get_address(const hdf5_ohdr_t* ohdr)
{
    return ohdr->address;
}

hdf5_size_t hdf5_ohdr_calc_size(const hdf5_ohdr_t* ohdr)
{
    /* 12 bytes prefix + 4 bytes padding + mensajes */
    return HDF5_OHDR_PREFIX_SIZE + 4 + ohdr->header_size;
}