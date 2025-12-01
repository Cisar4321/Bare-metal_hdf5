/**
 * @file hdf5_snod.h
 * @brief Symbol Table Node (SNOD) para HDF5
 */

#ifndef HDF5_SNOD_H
#define HDF5_SNOD_H

#include "../HDF5_STRUC/hdf5_master_structs.h"

/**
 * @brief Inicializa un SNOD
 */
void hdf5_snod_init(hdf5_snod_t* snod);

/**
 * @brief Agrega una entrada de dataset al SNOD
 */
hdf5_status_t hdf5_snod_add_dataset(hdf5_snod_t* snod,
                                     hdf5_u64_t name_offset,
                                     hdf5_u64_t obj_header_addr);

/**
 * @brief Agrega una entrada de grupo al SNOD
 */
hdf5_status_t hdf5_snod_add_group(hdf5_snod_t* snod,
                                   hdf5_u64_t name_offset,
                                   hdf5_u64_t obj_header_addr,
                                   hdf5_u64_t btree_addr,
                                   hdf5_u64_t heap_addr);

/**
 * @brief Escribe el SNOD al archivo
 * @param snod SNOD a escribir
 * @param io Contexto de I/O
 * @param node_size Tamaño del nodo (para padding)
 */
hdf5_status_t hdf5_snod_write(hdf5_snod_t* snod, hdf5_io_t* io,
                               hdf5_size_t node_size);

/**
 * @brief Obtiene la dirección del SNOD
 */
hdf5_u64_t hdf5_snod_get_address(const hdf5_snod_t* snod);

#endif /* HDF5_SNOD_H */