/**
 * @file hdf5_file.h
 * @brief API principal para crear archivos HDF5
 * 
 * Este archivo proporciona la interfaz de alto nivel para crear
 * archivos HDF5 válidos desde bare-metal.
 * 
 * Uso típico:
 * 
 * 1. Inicializar el archivo con hdf5_file_init()
 * 2. Registrar callback de escritura con hdf5_file_set_write_callback()
 * 3. Crear grupos con hdf5_file_create_group()
 * 4. Crear datasets con hdf5_file_create_dataset()
 * 5. Escribir datos con hdf5_file_write_dataset()
 * 6. Cerrar con hdf5_file_close()
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_FILE_H
#define HDF5_FILE_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"
#include "../HDF5_STRUC/hdf5_master_structs.h"
#include "hdf5_io.h"
#include "hdf5_superblock.h"
#include "hdf5_group.h"
#include "hdf5_dataset.h"
#include "hdf5_datatype.h"

/*===========================================================================*/
/*                         CONFIGURACIÓN                                     */
/*===========================================================================*/

/**
 * @brief Máximo número de grupos (incluyendo root)
 */
#define HDF5_FILE_MAX_GROUPS        16

/**
 * @brief Máximo número de datasets
 */
#define HDF5_FILE_MAX_DATASETS      64

/*===========================================================================*/
/*                         ESTRUCTURAS                                       */
/*===========================================================================*/

/**
 * @brief Handle de archivo HDF5
 */
typedef struct {
    hdf5_io_context_t       io;             /* Contexto de I/O */
    hdf5_superblock_state_t superblock;     /* Estado del superblock */
    hdf5_superblock_config_t config;        /* Configuración */
    
    /* Root group */
    hdf5_group_t            root_group;
    
    /* Grupos adicionales */
    hdf5_group_t            groups[HDF5_FILE_MAX_GROUPS];
    uint16_t                num_groups;
    
    /* Datasets */
    hdf5_dataset_t          datasets[HDF5_FILE_MAX_DATASETS];
    uint16_t                num_datasets;
    
    /* Estado */
    hdf5_bool_t             initialized;
    hdf5_bool_t             finalized;
} hdf5_file_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Inicializa un nuevo archivo HDF5
 * 
 * @param file      Puntero al handle del archivo
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_file_init(hdf5_file_t* file);

/**
 * @brief Registra el callback de escritura
 * 
 * Esta función DEBE llamarse antes de cualquier operación de escritura.
 * 
 * @param file      Handle del archivo
 * @param write_fn  Función de escritura
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_file_set_write_callback(hdf5_file_t* file, 
                                            hdf5_write_fn write_fn);

/**
 * @brief Crea un grupo en el archivo
 * 
 * @param file      Handle del archivo
 * @param path      Path del grupo (e.g., "/sensores" o "/data/raw")
 * @return          Índice del grupo (>= 0) o código de error (< 0)
 */
int32_t hdf5_file_create_group(hdf5_file_t* file, const char* path);

/**
 * @brief Crea un dataset 1D
 * 
 * @param file          Handle del archivo
 * @param group_idx     Índice del grupo padre (-1 para root)
 * @param name          Nombre del dataset
 * @param type_id       Tipo de datos
 * @param count         Número de elementos
 * @return              Índice del dataset (>= 0) o código de error (< 0)
 */
int32_t hdf5_file_create_dataset_1d(hdf5_file_t* file,
                                     int32_t group_idx,
                                     const char* name,
                                     hdf5_type_id_t type_id,
                                     uint64_t count);

/**
 * @brief Crea un dataset N-dimensional
 * 
 * @param file          Handle del archivo
 * @param group_idx     Índice del grupo padre (-1 para root)
 * @param name          Nombre del dataset
 * @param type_id       Tipo de datos
 * @param rank          Número de dimensiones
 * @param dims          Array de dimensiones
 * @return              Índice del dataset (>= 0) o código de error (< 0)
 */
int32_t hdf5_file_create_dataset_nd(hdf5_file_t* file,
                                     int32_t group_idx,
                                     const char* name,
                                     hdf5_type_id_t type_id,
                                     uint8_t rank,
                                     const uint64_t* dims);

/**
 * @brief Escribe datos a un dataset
 * 
 * @param file          Handle del archivo
 * @param dataset_idx   Índice del dataset
 * @param data          Puntero a los datos
 * @return              HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_file_write_dataset(hdf5_file_t* file,
                                       int32_t dataset_idx,
                                       const void* data);

/**
 * @brief Cierra el archivo HDF5
 * 
 * Esta función:
 * 1. Escribe todos los grupos pendientes
 * 2. Escribe el root group
 * 3. Escribe el superblock
 * 4. Actualiza el EOF
 * 
 * @param file      Handle del archivo
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_file_close(hdf5_file_t* file);

/**
 * @brief Obtiene el tamaño actual del archivo
 * 
 * @param file      Handle del archivo
 * @return          Tamaño en bytes
 */
uint64_t hdf5_file_get_size(const hdf5_file_t* file);

/*===========================================================================*/
/*                    HELPERS PARA TIPOS COMUNES                             */
/*===========================================================================*/

/**
 * @brief Crea un dataset de enteros de 32 bits
 */
static inline int32_t hdf5_file_create_dataset_int32(hdf5_file_t* file,
                                                      int32_t group_idx,
                                                      const char* name,
                                                      uint64_t count)
{
    return hdf5_file_create_dataset_1d(file, group_idx, name, 
                                        HDF5_TYPE_INT32, count);
}

/**
 * @brief Crea un dataset de floats
 */
static inline int32_t hdf5_file_create_dataset_float(hdf5_file_t* file,
                                                      int32_t group_idx,
                                                      const char* name,
                                                      uint64_t count)
{
    return hdf5_file_create_dataset_1d(file, group_idx, name, 
                                        HDF5_TYPE_FLOAT32, count);
}

/**
 * @brief Crea un dataset de doubles
 */
static inline int32_t hdf5_file_create_dataset_double(hdf5_file_t* file,
                                                       int32_t group_idx,
                                                       const char* name,
                                                       uint64_t count)
{
    return hdf5_file_create_dataset_1d(file, group_idx, name, 
                                        HDF5_TYPE_FLOAT64, count);
}

#endif /* HDF5_FILE_H */