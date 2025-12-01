/**
 * @file hdf5_io.h
 * @brief Capa de abstracción de I/O para HDF5 bare-metal
 * 
 * Esta capa permite que el usuario proporcione su propia función
 * de escritura, haciendo la librería independiente del hardware.
 * 
 * Para usar en Zynq bare-metal, el usuario debe:
 * 1. Implementar una función que escriba bytes a SD card / memoria / etc.
 * 2. Registrarla con hdf5_io_set_write_callback()
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_IO_H
#define HDF5_IO_H

#include "../HDF5_STRUC/hdf5_types.h"
#include "../HDF5_STRUC/hdf5_constants.h"

/*===========================================================================*/
/*                         TIPOS DE CALLBACK                                 */
/*===========================================================================*/

/**
 * @brief Callback para escritura de bytes
 * 
 * @param buffer    Puntero a los datos a escribir
 * @param size      Número de bytes a escribir
 * @param offset    Offset en el archivo donde escribir
 * @return          Número de bytes escritos, o negativo en error
 */
typedef int32_t (*hdf5_write_fn)(const void* buffer, size_t size, uint64_t offset);

/**
 * @brief Callback para lectura de bytes (opcional, para verificación)
 * 
 * @param buffer    Buffer donde almacenar los datos leídos
 * @param size      Número de bytes a leer
 * @param offset    Offset en el archivo desde donde leer
 * @return          Número de bytes leídos, o negativo en error
 */
typedef int32_t (*hdf5_read_fn)(void* buffer, size_t size, uint64_t offset);

/**
 * @brief Callback para flush/sync del archivo
 * 
 * @return          0 en éxito, negativo en error
 */
typedef int32_t (*hdf5_flush_fn)(void);

/*===========================================================================*/
/*                         ESTRUCTURA DE I/O                                 */
/*===========================================================================*/

/**
 * @brief Contexto de I/O
 * 
 * Mantiene el estado de las operaciones de I/O y los callbacks registrados.
 */
typedef struct {
    hdf5_write_fn   write_callback;     /* Función de escritura */
    hdf5_read_fn    read_callback;      /* Función de lectura (opcional) */
    hdf5_flush_fn   flush_callback;     /* Función de flush (opcional) */
    uint64_t        current_offset;     /* Posición actual de escritura */
    uint64_t        bytes_written;      /* Total de bytes escritos */
    hdf5_bool_t     initialized;        /* Flag de inicialización */
} hdf5_io_context_t;

/*===========================================================================*/
/*                         FUNCIONES PÚBLICAS                                */
/*===========================================================================*/

/**
 * @brief Inicializa el contexto de I/O
 * 
 * @param ctx       Puntero al contexto a inicializar
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_init(hdf5_io_context_t* ctx);

/**
 * @brief Registra el callback de escritura
 * 
 * @param ctx       Contexto de I/O
 * @param write_fn  Función de escritura a registrar
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_set_write_callback(hdf5_io_context_t* ctx, hdf5_write_fn write_fn);

/**
 * @brief Registra el callback de lectura (opcional)
 * 
 * @param ctx       Contexto de I/O
 * @param read_fn   Función de lectura a registrar
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_set_read_callback(hdf5_io_context_t* ctx, hdf5_read_fn read_fn);

/**
 * @brief Registra el callback de flush (opcional)
 * 
 * @param ctx       Contexto de I/O
 * @param flush_fn  Función de flush a registrar
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_set_flush_callback(hdf5_io_context_t* ctx, hdf5_flush_fn flush_fn);

/**
 * @brief Escribe bytes al archivo
 * 
 * @param ctx       Contexto de I/O
 * @param buffer    Datos a escribir
 * @param size      Número de bytes
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_write(hdf5_io_context_t* ctx, const void* buffer, size_t size);

/**
 * @brief Escribe bytes en una posición específica
 * 
 * @param ctx       Contexto de I/O
 * @param buffer    Datos a escribir
 * @param size      Número de bytes
 * @param offset    Posición donde escribir
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_write_at(hdf5_io_context_t* ctx, const void* buffer, 
                                size_t size, uint64_t offset);

/**
 * @brief Escribe padding (bytes cero) hasta alinear a frontera
 * 
 * @param ctx       Contexto de I/O
 * @param alignment Alineación deseada (debe ser potencia de 2)
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_write_padding(hdf5_io_context_t* ctx, size_t alignment);

/**
 * @brief Escribe un valor de 8 bits
 */
hdf5_status_t hdf5_io_write_u8(hdf5_io_context_t* ctx, uint8_t value);

/**
 * @brief Escribe un valor de 16 bits (little-endian)
 */
hdf5_status_t hdf5_io_write_u16(hdf5_io_context_t* ctx, uint16_t value);

/**
 * @brief Escribe un valor de 32 bits (little-endian)
 */
hdf5_status_t hdf5_io_write_u32(hdf5_io_context_t* ctx, uint32_t value);

/**
 * @brief Escribe un valor de 64 bits (little-endian)
 */
hdf5_status_t hdf5_io_write_u64(hdf5_io_context_t* ctx, uint64_t value);

/**
 * @brief Escribe N bytes de ceros
 * 
 * @param ctx       Contexto de I/O
 * @param count     Número de bytes cero a escribir
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_write_zeros(hdf5_io_context_t* ctx, size_t count);

/**
 * @brief Obtiene la posición actual de escritura
 * 
 * @param ctx       Contexto de I/O
 * @return          Offset actual
 */
uint64_t hdf5_io_get_offset(const hdf5_io_context_t* ctx);

/**
 * @brief Establece la posición de escritura
 * 
 * @param ctx       Contexto de I/O
 * @param offset    Nueva posición
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_set_offset(hdf5_io_context_t* ctx, uint64_t offset);

/**
 * @brief Avanza la posición de escritura
 * 
 * @param ctx       Contexto de I/O
 * @param bytes     Número de bytes a avanzar
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_skip(hdf5_io_context_t* ctx, size_t bytes);

/**
 * @brief Flush del archivo (si hay callback registrado)
 * 
 * @param ctx       Contexto de I/O
 * @return          HDF5_SUCCESS o código de error
 */
hdf5_status_t hdf5_io_flush(hdf5_io_context_t* ctx);

/**
 * @brief Obtiene el total de bytes escritos
 * 
 * @param ctx       Contexto de I/O
 * @return          Total de bytes
 */
uint64_t hdf5_io_get_bytes_written(const hdf5_io_context_t* ctx);

#endif /* HDF5_IO_H */