/**
 * @file hdf5_types.h
 * @brief Tipos básicos portables para HDF5 bare-metal
 * 
 * Este archivo define tipos de datos portables para sistemas bare-metal
 * sin dependencia de stdint.h (aunque lo usamos si está disponible).
 * 
 * Compatible con ARM Cortex-A9 (Zynq-7000)
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_TYPES_H
#define HDF5_TYPES_H

/*===========================================================================*/
/*                         CONFIGURACIÓN DE PLATAFORMA                       */
/*===========================================================================*/

/* Detectar si tenemos stdint.h disponible */
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L)
    #define HDF5_HAS_STDINT 1
#elif defined(__GNUC__) || defined(__clang__)
    #define HDF5_HAS_STDINT 1
#else
    #define HDF5_HAS_STDINT 0
#endif

#if HDF5_HAS_STDINT
    #include <stdint.h>
    #include <stddef.h>
#else
    /* Definiciones manuales para sistemas sin stdint.h */
    typedef unsigned char       uint8_t;
    typedef signed char         int8_t;
    typedef unsigned short      uint16_t;
    typedef signed short        int16_t;
    typedef unsigned int        uint32_t;
    typedef signed int          int32_t;
    typedef unsigned long long  uint64_t;
    typedef signed long long    int64_t;
    typedef unsigned int        size_t;
    typedef signed int          ptrdiff_t;
#endif

/*===========================================================================*/
/*                         TIPOS ESPECÍFICOS HDF5                            */
/*===========================================================================*/

/**
 * @brief Offset dentro del archivo HDF5 (64-bit para archivos grandes)
 */
typedef uint64_t hdf5_offset_t;

/**
 * @brief Longitud/tamaño dentro del archivo HDF5
 */
typedef uint64_t hdf5_length_t;

/**
 * @brief Dirección indefinida en HDF5 (todos los bits en 1)
 */
#define HDF5_UNDEFINED_ADDR     ((hdf5_offset_t)0xFFFFFFFFFFFFFFFFULL)

/**
 * @brief Tamaño indefinido
 */
#define HDF5_UNDEFINED_SIZE     ((hdf5_length_t)0xFFFFFFFFFFFFFFFFULL)

/**
 * @brief Tipo booleano simple
 */
typedef uint8_t hdf5_bool_t;
#define HDF5_TRUE   1
#define HDF5_FALSE  0

/**
 * @brief Códigos de retorno
 */
typedef enum {
    HDF5_SUCCESS = 0,
    HDF5_ERR_NULL_POINTER = -1,
    HDF5_ERR_INVALID_PARAM = -2,
    HDF5_ERR_WRITE_FAILED = -3,
    HDF5_ERR_MEMORY = -4,
    HDF5_ERR_BUFFER_TOO_SMALL = -5,
    HDF5_ERR_INVALID_STATE = -6,
    HDF5_ERR_NOT_FOUND = -7,
    HDF5_ERR_FULL = -8,
    HDF5_ERR_INVALID_FORMAT = -9
} hdf5_status_t;

/*===========================================================================*/
/*                         TIPOS DE DATOS HDF5                               */
/*===========================================================================*/

/**
 * @brief Clases de tipos de datos HDF5
 * Según la especificación HDF5, cada tipo tiene una clase
 */
typedef enum {
    HDF5_DTYPE_FIXED_POINT  = 0,    /* Enteros */
    HDF5_DTYPE_FLOATING     = 1,    /* Punto flotante */
    HDF5_DTYPE_TIME         = 2,    /* Tiempo */
    HDF5_DTYPE_STRING       = 3,    /* Cadenas */
    HDF5_DTYPE_BITFIELD     = 4,    /* Campos de bits */
    HDF5_DTYPE_OPAQUE       = 5,    /* Opaco */
    HDF5_DTYPE_COMPOUND     = 6,    /* Compuesto */
    HDF5_DTYPE_REFERENCE    = 7,    /* Referencia */
    HDF5_DTYPE_ENUM         = 8,    /* Enumeración */
    HDF5_DTYPE_VLEN         = 9,    /* Longitud variable */
    HDF5_DTYPE_ARRAY        = 10    /* Array */
} hdf5_dtype_class_t;

/**
 * @brief Orden de bytes
 */
typedef enum {
    HDF5_BYTE_ORDER_LE = 0,         /* Little-endian (ARM default) */
    HDF5_BYTE_ORDER_BE = 1,         /* Big-endian */
    HDF5_BYTE_ORDER_VAX = 2         /* VAX mixed */
} hdf5_byte_order_t;

/**
 * @brief Tipos de layout de datos
 */
typedef enum {
    HDF5_LAYOUT_COMPACT    = 0,     /* Datos en el object header */
    HDF5_LAYOUT_CONTIGUOUS = 1,     /* Datos contiguos en archivo */
    HDF5_LAYOUT_CHUNKED    = 2      /* Datos en chunks */
} hdf5_layout_t;

/*===========================================================================*/
/*                         MACROS DE UTILIDAD                                */
/*===========================================================================*/

/**
 * @brief Alineación a frontera de N bytes
 */
#define HDF5_ALIGN(x, n)    (((x) + ((n) - 1)) & ~((n) - 1))

/**
 * @brief Alineación a 8 bytes (requerido por HDF5)
 */
#define HDF5_ALIGN8(x)      HDF5_ALIGN(x, 8)

/**
 * @brief Mínimo de dos valores
 */
#define HDF5_MIN(a, b)      (((a) < (b)) ? (a) : (b))

/**
 * @brief Máximo de dos valores
 */
#define HDF5_MAX(a, b)      (((a) > (b)) ? (a) : (b))

/**
 * @brief Marca una variable como no usada (evita warnings)
 */
#define HDF5_UNUSED(x)      ((void)(x))

/**
 * @brief NULL si no está definido
 */
#ifndef NULL
    #define NULL ((void*)0)
#endif

/*===========================================================================*/
/*                    CONFIGURACIÓN DE TAMAÑOS DE OFFSET                     */
/*===========================================================================*/

/**
 * Configuración estándar para HDF5:
 * - Offsets de 8 bytes (soporta archivos > 4GB)
 * - Lengths de 8 bytes
 * 
 * Estos valores se escriben en el superblock y deben ser consistentes.
 */
#define HDF5_SIZEOF_OFFSET  8
#define HDF5_SIZEOF_LENGTH  8

/*===========================================================================*/
/*                    ESTRUCTURA BÁSICA DE DIMENSIONES                       */
/*===========================================================================*/

/**
 * @brief Máximo número de dimensiones soportadas
 */
#define HDF5_MAX_DIMS       32

/**
 * @brief Dimensión ilimitada
 */
#define HDF5_UNLIMITED      HDF5_UNDEFINED_SIZE

#endif /* HDF5_TYPES_H */