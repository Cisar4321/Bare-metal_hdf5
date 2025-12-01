/**
 * @file hdf5_constants.h
 * @brief Constantes del formato HDF5 - Signatures, Magic Numbers, Offsets
 * 
 * Este archivo contiene todas las constantes definidas en la especificación
 * del formato de archivo HDF5. Basado en HDF5 File Format Specification
 * versión 1.8/2.0.
 * 
 * Referencias:
 * - HDF5 File Format Specification (hdfgroup.org)
 * - HDF5 1.8 y 1.10 source code
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_CONSTANTS_H
#define HDF5_CONSTANTS_H

#include "hdf5_types.h"

/*===========================================================================*/
/*                         SIGNATURE DEL ARCHIVO                             */
/*===========================================================================*/

/**
 * @brief Signature del archivo HDF5 (8 bytes)
 * 
 * Los primeros 8 bytes de todo archivo HDF5 válido.
 * Secuencia: 0x89 'H' 'D' 'F' '\r' '\n' 0x1A '\n'
 * 
 * Esto permite:
 * - Detectar el formato (0x89 + "HDF")
 * - Detectar corrupción de texto (CR/LF conversions)
 * - Detectar truncamiento (EOF marker 0x1A)
 */
#define HDF5_SIGNATURE_0    0x89
#define HDF5_SIGNATURE_1    0x48    /* 'H' */
#define HDF5_SIGNATURE_2    0x44    /* 'D' */
#define HDF5_SIGNATURE_3    0x46    /* 'F' */
#define HDF5_SIGNATURE_4    0x0D    /* '\r' */
#define HDF5_SIGNATURE_5    0x0A    /* '\n' */
#define HDF5_SIGNATURE_6    0x1A    /* Ctrl-Z (EOF marker DOS) */
#define HDF5_SIGNATURE_7    0x0A    /* '\n' */

#define HDF5_SIGNATURE_SIZE 8

/**
 * @brief Offsets válidos donde puede aparecer el superblock
 * El superblock puede estar en offset 0, 512, 1024, 2048, etc.
 * (potencias de 2 >= 512, o 0)
 */
#define HDF5_SUPERBLOCK_OFFSET_0    0
#define HDF5_SUPERBLOCK_OFFSET_1    512
#define HDF5_SUPERBLOCK_OFFSET_2    1024
#define HDF5_SUPERBLOCK_OFFSET_3    2048

/*===========================================================================*/
/*                         VERSIONES DEL SUPERBLOCK                          */
/*===========================================================================*/

/**
 * @brief Versiones del superblock
 * 
 * Versión 0: Original, soporta symbol tables
 * Versión 1: Igual que 0 pero con B-tree k-values almacenados
 * Versión 2: Nueva estructura simplificada (HDF5 1.8+)
 * Versión 3: Igual que 2 con file consistency flags (HDF5 1.10+)
 * 
 * Usaremos versión 0 por máxima compatibilidad.
 */
#define HDF5_SUPERBLOCK_VERSION_0   0
#define HDF5_SUPERBLOCK_VERSION_1   1
#define HDF5_SUPERBLOCK_VERSION_2   2
#define HDF5_SUPERBLOCK_VERSION_3   3

/**
 * @brief Versión del Free Space Manager (en superblock v0/v1)
 */
#define HDF5_FREESPACE_VERSION      0

/**
 * @brief Versión del Root Group Symbol Table Entry (en superblock v0/v1)
 */
#define HDF5_SYMBOL_TABLE_VERSION   0

/**
 * @brief Versión del Shared Header Message (en superblock v0/v1)
 */
#define HDF5_SHARED_HEADER_VERSION  0

/*===========================================================================*/
/*                         TAMAÑOS DEL SUPERBLOCK v0                         */
/*===========================================================================*/

/**
 * @brief Tamaño del superblock versión 0
 * 
 * Estructura:
 * - Signature: 8 bytes
 * - Superblock version: 1 byte
 * - Free-space storage version: 1 byte
 * - Root group symbol table entry version: 1 byte
 * - Reserved: 1 byte
 * - Shared header message format version: 1 byte
 * - Size of offsets: 1 byte
 * - Size of lengths: 1 byte
 * - Reserved: 1 byte
 * - Group leaf node K: 2 bytes
 * - Group internal node K: 2 bytes
 * - File consistency flags: 4 bytes
 * - Base address: sizeof_offset bytes
 * - Free-space info address: sizeof_offset bytes
 * - End of file address: sizeof_offset bytes
 * - Driver info block address: sizeof_offset bytes
 * - Root group symbol table entry: variable
 */
#define HDF5_SUPERBLOCK_V0_FIXED_SIZE   24  /* Parte fija sin offsets */

/*===========================================================================*/
/*                         OBJECT HEADER                                     */
/*===========================================================================*/

/**
 * @brief Signature del Object Header versión 2
 * "OHDR" en ASCII
 */
#define HDF5_OHDR_SIGNATURE_0   0x4F    /* 'O' */
#define HDF5_OHDR_SIGNATURE_1   0x48    /* 'H' */
#define HDF5_OHDR_SIGNATURE_2   0x44    /* 'D' */
#define HDF5_OHDR_SIGNATURE_3   0x52    /* 'R' */

/**
 * @brief Versiones del Object Header
 */
#define HDF5_OHDR_VERSION_1     1
#define HDF5_OHDR_VERSION_2     2

/**
 * @brief Tipos de mensajes en Object Header
 */
#define HDF5_MSG_NIL            0x0000  /* NIL - padding/deleted */
#define HDF5_MSG_DATASPACE      0x0001  /* Dataspace */
#define HDF5_MSG_LINK_INFO      0x0002  /* Link Info (v1.8+) */
#define HDF5_MSG_DATATYPE       0x0003  /* Datatype */
#define HDF5_MSG_FILL_VALUE_OLD 0x0004  /* Fill Value (old) */
#define HDF5_MSG_FILL_VALUE     0x0005  /* Fill Value */
#define HDF5_MSG_LINK           0x0006  /* Link */
#define HDF5_MSG_EXTERNAL       0x0007  /* External Data Files */
#define HDF5_MSG_LAYOUT         0x0008  /* Data Layout */
#define HDF5_MSG_BOGUS          0x0009  /* Bogus (testing) */
#define HDF5_MSG_GROUP_INFO     0x000A  /* Group Info */
#define HDF5_MSG_FILTER         0x000B  /* Filter Pipeline */
#define HDF5_MSG_ATTRIBUTE      0x000C  /* Attribute */
#define HDF5_MSG_COMMENT        0x000D  /* Object Comment */
#define HDF5_MSG_MODIFICATION   0x000E  /* Object Modification Time (old) */
#define HDF5_MSG_SHARED_TABLE   0x000F  /* Shared Message Table */
#define HDF5_MSG_CONTINUATION   0x0010  /* Object Header Continuation */
#define HDF5_MSG_SYMBOL_TABLE   0x0011  /* Symbol Table */
#define HDF5_MSG_MODIFICATION2  0x0012  /* Object Modification Time */
#define HDF5_MSG_BTREE_K        0x0013  /* B-tree 'K' Values */
#define HDF5_MSG_DRIVER_INFO    0x0014  /* Driver Info */
#define HDF5_MSG_AINFO          0x0015  /* Attribute Info */
#define HDF5_MSG_REFCOUNT       0x0016  /* Object Reference Count */
#define HDF5_MSG_FSINFO         0x0017  /* File Space Info */

/**
 * @brief Flags de mensajes
 */
#define HDF5_MSG_FLAG_CONSTANT      0x01  /* Mensaje es constante */
#define HDF5_MSG_FLAG_SHARED        0x02  /* Mensaje es compartido */
#define HDF5_MSG_FLAG_NOT_SHARED    0x04  /* No debe ser compartido */
#define HDF5_MSG_FLAG_FAIL_IF_UNK   0x08  /* Fallar si desconocido (write) */
#define HDF5_MSG_FLAG_MARK_MODIFIED 0x10  /* Marcar modificado si desconocido */
#define HDF5_MSG_FLAG_WAS_UNKNOWN   0x20  /* Era desconocido */
#define HDF5_MSG_FLAG_SHAREABLE     0x40  /* Puede ser compartido */
#define HDF5_MSG_FLAG_FAIL_IF_UNK2  0x80  /* Fallar si desconocido siempre */

/*===========================================================================*/
/*                         SYMBOL TABLE                                      */
/*===========================================================================*/

/**
 * @brief Signature del Symbol Table Node
 * "SNOD" en ASCII
 */
#define HDF5_SNOD_SIGNATURE_0   0x53    /* 'S' */
#define HDF5_SNOD_SIGNATURE_1   0x4E    /* 'N' */
#define HDF5_SNOD_SIGNATURE_2   0x4F    /* 'O' */
#define HDF5_SNOD_SIGNATURE_3   0x44    /* 'D' */

/**
 * @brief Versión del Symbol Table Node
 */
#define HDF5_SNOD_VERSION       1

/**
 * @brief Tipos de cache en Symbol Table Entry
 */
#define HDF5_SYMTAB_CACHE_NONE      0   /* Sin cache */
#define HDF5_SYMTAB_CACHE_GROUP     1   /* Cache de grupo (symbol table) */
#define HDF5_SYMTAB_CACHE_SLINK     2   /* Soft link */

/**
 * @brief Tamaño del scratch-pad space en Symbol Table Entry
 */
#define HDF5_SYMTAB_SCRATCH_SIZE    16

/*===========================================================================*/
/*                         B-TREE                                            */
/*===========================================================================*/

/**
 * @brief Signature del B-tree Node versión 1
 * "TREE" en ASCII
 */
#define HDF5_BTREE_SIGNATURE_0  0x54    /* 'T' */
#define HDF5_BTREE_SIGNATURE_1  0x52    /* 'R' */
#define HDF5_BTREE_SIGNATURE_2  0x45    /* 'E' */
#define HDF5_BTREE_SIGNATURE_3  0x45    /* 'E' */

/**
 * @brief Signature del B-tree Node versión 2
 * "BTHD" para header, "BTLF" para leaf, "BTIN" para internal
 */
#define HDF5_BTREE2_HDR_SIGNATURE   "BTHD"
#define HDF5_BTREE2_LEAF_SIGNATURE  "BTLF"
#define HDF5_BTREE2_INT_SIGNATURE   "BTIN"

/**
 * @brief Tipos de B-tree versión 1
 */
#define HDF5_BTREE_TYPE_GROUP   0   /* B-tree para grupos (symbol table) */
#define HDF5_BTREE_TYPE_CHUNK   1   /* B-tree para chunked datasets */

/**
 * @brief Valores K por defecto para B-trees
 * K es el número máximo de hijos en nodos internos / 2
 */
#define HDF5_BTREE_K_GROUP_LEAF     4   /* Nodos hoja de grupos */
#define HDF5_BTREE_K_GROUP_INTERNAL 16  /* Nodos internos de grupos */
#define HDF5_BTREE_K_CHUNK          32  /* Chunked datasets */

/*===========================================================================*/
/*                         LOCAL HEAP                                        */
/*===========================================================================*/

/**
 * @brief Signature del Local Heap
 * "HEAP" en ASCII
 */
#define HDF5_HEAP_SIGNATURE_0   0x48    /* 'H' */
#define HDF5_HEAP_SIGNATURE_1   0x45    /* 'E' */
#define HDF5_HEAP_SIGNATURE_2   0x41    /* 'A' */
#define HDF5_HEAP_SIGNATURE_3   0x50    /* 'P' */

/**
 * @brief Versión del Local Heap
 */
#define HDF5_HEAP_VERSION       0

/**
 * @brief Tamaño mínimo del heap data
 */
#define HDF5_HEAP_MIN_SIZE      128

/*===========================================================================*/
/*                         GLOBAL HEAP                                       */
/*===========================================================================*/

/**
 * @brief Signature del Global Heap Collection
 * "GCOL" en ASCII
 */
#define HDF5_GCOL_SIGNATURE_0   0x47    /* 'G' */
#define HDF5_GCOL_SIGNATURE_1   0x43    /* 'C' */
#define HDF5_GCOL_SIGNATURE_2   0x4F    /* 'O' */
#define HDF5_GCOL_SIGNATURE_3   0x4C    /* 'L' */

#define HDF5_GCOL_VERSION       1

/*===========================================================================*/
/*                         FRACTAL HEAP (v1.8+)                              */
/*===========================================================================*/

/**
 * @brief Signature del Fractal Heap Header
 * "FRHP" en ASCII
 */
#define HDF5_FRHP_SIGNATURE     "FRHP"

/*===========================================================================*/
/*                         DATASPACE                                         */
/*===========================================================================*/

/**
 * @brief Versiones del mensaje Dataspace
 */
#define HDF5_DATASPACE_VERSION_1    1
#define HDF5_DATASPACE_VERSION_2    2

/**
 * @brief Tipos de dataspace
 */
#define HDF5_DATASPACE_SCALAR   0   /* Escalar (0 dimensiones) */
#define HDF5_DATASPACE_SIMPLE   1   /* Simple (array N-dimensional) */
#define HDF5_DATASPACE_NULL     2   /* Null (sin datos) */

/**
 * @brief Flags del dataspace
 */
#define HDF5_DATASPACE_MAX_DIMS_PRESENT 0x01

/*===========================================================================*/
/*                         DATATYPE                                          */
/*===========================================================================*/

/**
 * @brief Versiones del mensaje Datatype
 */
#define HDF5_DATATYPE_VERSION_1 1
#define HDF5_DATATYPE_VERSION_2 2
#define HDF5_DATATYPE_VERSION_3 3

/**
 * @brief Clases de datatype (primeros 4 bits del byte class+flags)
 */
#define HDF5_DATATYPE_CLASS_FIXED   0   /* Fixed-point (integers) */
#define HDF5_DATATYPE_CLASS_FLOAT   1   /* Floating-point */
#define HDF5_DATATYPE_CLASS_TIME    2   /* Time */
#define HDF5_DATATYPE_CLASS_STRING  3   /* String */
#define HDF5_DATATYPE_CLASS_BITFLD  4   /* Bit field */
#define HDF5_DATATYPE_CLASS_OPAQUE  5   /* Opaque */
#define HDF5_DATATYPE_CLASS_COMP    6   /* Compound */
#define HDF5_DATATYPE_CLASS_REF     7   /* Reference */
#define HDF5_DATATYPE_CLASS_ENUM    8   /* Enumeration */
#define HDF5_DATATYPE_CLASS_VLEN    9   /* Variable-length */
#define HDF5_DATATYPE_CLASS_ARRAY   10  /* Array */

/**
 * @brief Flags para Fixed-Point (enteros)
 */
#define HDF5_DTYPE_FP_BYTE_ORDER_LE     0x00    /* Little-endian */
#define HDF5_DTYPE_FP_BYTE_ORDER_BE     0x01    /* Big-endian */
#define HDF5_DTYPE_FP_LO_PAD            0x02    /* Low bits padding */
#define HDF5_DTYPE_FP_HI_PAD            0x04    /* High bits padding */
#define HDF5_DTYPE_FP_SIGNED            0x08    /* Signed integer */

/**
 * @brief Flags para Floating-Point
 */
#define HDF5_DTYPE_FL_BYTE_ORDER_LE     0x00
#define HDF5_DTYPE_FL_BYTE_ORDER_BE     0x01
#define HDF5_DTYPE_FL_LO_PAD            0x02
#define HDF5_DTYPE_FL_HI_PAD            0x04
#define HDF5_DTYPE_FL_INT_PAD           0x08

/*===========================================================================*/
/*                         FILL VALUE                                        */
/*===========================================================================*/

/**
 * @brief Versiones del mensaje Fill Value
 */
#define HDF5_FILL_VERSION_1     1
#define HDF5_FILL_VERSION_2     2
#define HDF5_FILL_VERSION_3     3

/**
 * @brief Allocation time
 */
#define HDF5_FILL_ALLOC_LATE        0   /* Allocate on first write */
#define HDF5_FILL_ALLOC_EARLY       1   /* Allocate at creation */
#define HDF5_FILL_ALLOC_INCR        2   /* Incremental allocation */

/**
 * @brief Fill time
 */
#define HDF5_FILL_TIME_ALLOC        0   /* Fill at allocation time */
#define HDF5_FILL_TIME_NEVER        1   /* Never fill */
#define HDF5_FILL_TIME_IFSET        2   /* Fill if value is set */

/*===========================================================================*/
/*                         DATA LAYOUT                                       */
/*===========================================================================*/

/**
 * @brief Versiones del mensaje Data Layout
 */
#define HDF5_LAYOUT_VERSION_1   1
#define HDF5_LAYOUT_VERSION_2   2
#define HDF5_LAYOUT_VERSION_3   3
#define HDF5_LAYOUT_VERSION_4   4

/**
 * @brief Clases de layout
 */
#define HDF5_LAYOUT_CLASS_COMPACT    0
#define HDF5_LAYOUT_CLASS_CONTIGUOUS 1
#define HDF5_LAYOUT_CLASS_CHUNKED    2
#define HDF5_LAYOUT_CLASS_VIRTUAL    3   /* HDF5 1.10+ */

/*===========================================================================*/
/*                         ALINEACIÓN Y PADDING                              */
/*===========================================================================*/

/**
 * @brief Alineación requerida por HDF5
 */
#define HDF5_FILE_ALIGNMENT     8

/**
 * @brief Byte de padding
 */
#define HDF5_PADDING_BYTE       0x00

/*===========================================================================*/
/*                         FILE CONSISTENCY FLAGS                            */
/*===========================================================================*/

/**
 * @brief Flags de consistencia del archivo
 */
#define HDF5_FILE_OPEN_WRITE    0x01    /* Archivo abierto para escritura */
#define HDF5_FILE_SWMR_WRITE    0x04    /* Single Writer Multiple Readers */

/*===========================================================================*/
/*                         CHECKSUM                                          */
/*===========================================================================*/

/**
 * @brief Tamaño del checksum (usado en v2+ structures)
 */
#define HDF5_CHECKSUM_SIZE      4

/**
 * @brief Valor inicial del checksum
 */
#define HDF5_CHECKSUM_INITIAL   0xFFFFFFFF

#endif /* HDF5_CONSTANTS_H */