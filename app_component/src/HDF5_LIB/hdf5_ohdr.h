/**
 * @file hdf5_ohdr.h
 * @brief Object Header v1 para HDF5
 */

#ifndef HDF5_OHDR_H
#define HDF5_OHDR_H

#include "../HDF5_STRUC/hdf5_master_structs.h"

/**
 * @brief Inicializa un Object Header
 */
void hdf5_ohdr_init(hdf5_ohdr_t* ohdr);

/**
 * @brief Agrega mensaje de Symbol Table (para grupos)
 */
hdf5_status_t hdf5_ohdr_add_symbol_table(hdf5_ohdr_t* ohdr,
                                          hdf5_u64_t btree_addr,
                                          hdf5_u64_t heap_addr);

/**
 * @brief Agrega mensaje de Dataspace
 */
hdf5_status_t hdf5_ohdr_add_dataspace(hdf5_ohdr_t* ohdr,
                                       const hdf5_dataspace_t* ds);

/**
 * @brief Agrega mensaje de Datatype para enteros
 */
hdf5_status_t hdf5_ohdr_add_datatype_int(hdf5_ohdr_t* ohdr,
                                          hdf5_u32_t size,
                                          hdf5_bool_t is_signed);

/**
 * @brief Agrega mensaje de Datatype para floats
 */
hdf5_status_t hdf5_ohdr_add_datatype_float(hdf5_ohdr_t* ohdr,
                                            hdf5_u32_t size);

/**
 * @brief Agrega mensaje de Fill Value
 */
hdf5_status_t hdf5_ohdr_add_fill_value(hdf5_ohdr_t* ohdr);

/**
 * @brief Agrega mensaje de Data Layout (contiguous)
 */
hdf5_status_t hdf5_ohdr_add_layout_contiguous(hdf5_ohdr_t* ohdr,
                                               hdf5_u64_t data_addr,
                                               hdf5_u64_t data_size);

/**
 * @brief Escribe el Object Header al archivo
 * @param ohdr Object Header
 * @param io Contexto de I/O
 * @param total_size Tamaño total del header (para padding)
 */
hdf5_status_t hdf5_ohdr_write(hdf5_ohdr_t* ohdr, hdf5_io_t* io,
                               hdf5_size_t total_size);

/**
 * @brief Obtiene la dirección del Object Header
 */
hdf5_u64_t hdf5_ohdr_get_address(const hdf5_ohdr_t* ohdr);

/**
 * @brief Calcula el tamaño mínimo del Object Header
 */
hdf5_size_t hdf5_ohdr_calc_size(const hdf5_ohdr_t* ohdr);

#endif /* HDF5_OHDR_H */