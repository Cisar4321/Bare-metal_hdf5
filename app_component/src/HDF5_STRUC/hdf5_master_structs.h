/**
 * @file hdf5_master_structs.h
 * @brief Estructuras maestras del formato de archivo HDF5
 * 
 * Este archivo define todas las estructuras binarias del formato HDF5.
 * Las estructuras están empaquetadas (#pragma pack) para coincidir
 * exactamente con el layout binario del formato.
 * 
 * NOTA IMPORTANTE: HDF5 usa estructuras de tamaño variable en muchos
 * lugares (dependiendo de sizeof_offset y sizeof_length del superblock).
 * Estas estructuras definen la versión de 8 bytes para offsets/lengths.
 * 
 * @author HDF5 Bare-Metal Library
 * @version 1.0
 */

#ifndef HDF5_MASTER_STRUCTS_H
#define HDF5_MASTER_STRUCTS_H

#include "hdf5_types.h"
#include "hdf5_constants.h"

/*===========================================================================*/
/*                         PRAGMA PACK                                       */
/*===========================================================================*/

/* Asegurar empaquetado de estructuras (sin padding del compilador) */
#pragma pack(push, 1)

/*===========================================================================*/
/*                         SUPERBLOCK VERSION 0                              */
/*===========================================================================*/

/**
 * @brief Superblock versión 0 (la más compatible)
 * 
 * Esta es la estructura del superblock original de HDF5.
 * Está al inicio del archivo (offset 0, 512, 1024, o 2048).
 * 
 * Layout en memoria/disco:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       8     Signature
 * 8       1     Superblock version
 * 9       1     Free-space storage version
 * 10      1     Root group symbol table entry version
 * 11      1     Reserved (0)
 * 12      1     Shared header message format version
 * 13      1     Size of offsets
 * 14      1     Size of lengths
 * 15      1     Reserved (0)
 * 16      2     Group leaf node K
 * 18      2     Group internal node K
 * 20      4     File consistency flags
 * 24      8     Base address
 * 32      8     Address of free-space info
 * 40      8     End of file address
 * 48      8     Driver info block address
 * 56      var   Root group symbol table entry
 */
typedef struct {
    uint8_t     signature[8];           /* HDF5 file signature */
    uint8_t     superblock_version;     /* Version of superblock (0) */
    uint8_t     freespace_version;      /* Version of free-space storage (0) */
    uint8_t     root_group_version;     /* Version of root group symbol table entry (0) */
    uint8_t     reserved1;              /* Reserved (0) */
    uint8_t     shared_header_version;  /* Version of shared header message format (0) */
    uint8_t     sizeof_offset;          /* Size of offsets (8) */
    uint8_t     sizeof_length;          /* Size of lengths (8) */
    uint8_t     reserved2;              /* Reserved (0) */
    uint16_t    group_leaf_k;           /* Group leaf node K */
    uint16_t    group_internal_k;       /* Group internal node K */
    uint32_t    file_consistency;       /* File consistency flags */
    /* Los siguientes campos son de tamaño variable según sizeof_offset */
} hdf5_superblock_fixed_t;

/**
 * @brief Parte variable del superblock v0 (con offsets de 8 bytes)
 */
typedef struct {
    uint64_t    base_address;           /* Base address (usually 0) */
    uint64_t    freespace_address;      /* Address of free-space info */
    uint64_t    eof_address;            /* End of file address */
    uint64_t    driver_info_address;    /* Driver info block address */
} hdf5_superblock_addrs_t;

/*===========================================================================*/
/*                         SYMBOL TABLE ENTRY                                */
/*===========================================================================*/

/**
 * @brief Symbol Table Entry
 * 
 * Cada entrada en una symbol table representa un link a un objeto.
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       8     Link name offset (in local heap)
 * 8       8     Object header address
 * 16      4     Cache type
 * 20      4     Reserved
 * 24      16    Scratch-pad space (cache-specific)
 * 
 * Total: 40 bytes (con offsets de 8 bytes)
 */
typedef struct {
    uint64_t    link_name_offset;       /* Offset en el local heap del nombre */
    uint64_t    object_header_address;  /* Dirección del object header */
    uint32_t    cache_type;             /* Tipo de cache (0=none, 1=group, 2=slink) */
    uint32_t    reserved;               /* Reservado (0) */
    uint8_t     scratch[16];            /* Scratch-pad para cache info */
} hdf5_symbol_table_entry_t;

/**
 * @brief Scratch-pad para cache tipo 1 (grupo)
 * 
 * Contiene punteros a B-tree y local heap del grupo.
 */
typedef struct {
    uint64_t    btree_address;          /* Dirección del B-tree del grupo */
    uint64_t    heap_address;           /* Dirección del local heap del grupo */
} hdf5_symtab_group_cache_t;

/*===========================================================================*/
/*                         SYMBOL TABLE NODE                                 */
/*===========================================================================*/

/**
 * @brief Symbol Table Node Header
 * 
 * Los symbol table nodes contienen colecciones de symbol table entries.
 * Se acceden a través de B-trees.
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       4     Signature ("SNOD")
 * 4       1     Version (1)
 * 5       1     Reserved
 * 6       2     Number of symbols
 * 8       var   Symbol table entries
 */
typedef struct {
    uint8_t     signature[4];           /* "SNOD" */
    uint8_t     version;                /* Version (1) */
    uint8_t     reserved;               /* Reserved (0) */
    uint16_t    num_symbols;            /* Number of symbol table entries */
} hdf5_symbol_table_node_t;

/*===========================================================================*/
/*                         B-TREE VERSION 1                                  */
/*===========================================================================*/

/**
 * @brief B-tree Node Header (version 1)
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       4     Signature ("TREE")
 * 4       1     Node type (0=group, 1=chunked data)
 * 5       1     Node level (0=leaf)
 * 6       2     Entries used
 * 8       8     Left sibling address
 * 16      8     Right sibling address
 * 24      var   Keys and child pointers
 */
typedef struct {
    uint8_t     signature[4];           /* "TREE" */
    uint8_t     node_type;              /* 0=group, 1=chunked data */
    uint8_t     node_level;             /* Level (0=leaf) */
    uint16_t    entries_used;           /* Number of entries used */
    uint64_t    left_sibling;           /* Left sibling (UNDEFINED if none) */
    uint64_t    right_sibling;          /* Right sibling (UNDEFINED if none) */
} hdf5_btree_node_t;

/**
 * @brief B-tree Key para grupos (type 0)
 * 
 * La key es simplemente un offset en el local heap que apunta al nombre.
 */
typedef struct {
    uint64_t    local_heap_offset;      /* Offset del nombre en local heap */
} hdf5_btree_group_key_t;

/*===========================================================================*/
/*                         LOCAL HEAP                                        */
/*===========================================================================*/

/**
 * @brief Local Heap Header
 * 
 * El local heap almacena strings cortos (nombres de links).
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       4     Signature ("HEAP")
 * 4       1     Version (0)
 * 5       3     Reserved
 * 8       8     Data segment size
 * 16      8     Offset to free list head
 * 24      8     Address of data segment
 */
typedef struct {
    uint8_t     signature[4];           /* "HEAP" */
    uint8_t     version;                /* Version (0) */
    uint8_t     reserved[3];            /* Reserved */
    uint64_t    data_size;              /* Total size of data segment */
    uint64_t    free_list_offset;       /* Offset to head of free list */
    uint64_t    data_address;           /* Address of data segment */
} hdf5_local_heap_t;

/**
 * @brief Free list entry en el local heap
 */
typedef struct {
    uint64_t    next_offset;            /* Offset to next free block */
    uint64_t    size;                   /* Size of this free block */
} hdf5_heap_free_t;

/*===========================================================================*/
/*                         OBJECT HEADER VERSION 1                           */
/*===========================================================================*/

/**
 * @brief Object Header Prefix (version 1)
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       1     Version (1)
 * 1       1     Reserved
 * 2       2     Total number of header messages
 * 4       4     Object reference count
 * 8       4     Object header size (not including prefix)
 * 12      var   Header messages
 */
typedef struct {
    uint8_t     version;                /* Version (1) */
    uint8_t     reserved;               /* Reserved (0) */
    uint16_t    num_messages;           /* Total number of header messages */
    uint32_t    reference_count;        /* Object reference count */
    uint32_t    header_size;            /* Size of header messages */
} hdf5_object_header_v1_t;

/**
 * @brief Header Message Entry (version 1)
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       2     Message type
 * 2       2     Size of message data
 * 4       1     Flags
 * 5       3     Reserved
 * 8       var   Message data
 */
typedef struct {
    uint16_t    type;                   /* Message type */
    uint16_t    size;                   /* Size of message data */
    uint8_t     flags;                  /* Message flags */
    uint8_t     reserved[3];            /* Reserved */
} hdf5_message_header_t;

/*===========================================================================*/
/*                         DATASPACE MESSAGE                                 */
/*===========================================================================*/

/**
 * @brief Dataspace Message (version 1)
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       1     Version (1)
 * 1       1     Dimensionality (rank)
 * 2       1     Flags
 * 3       5     Reserved
 * 8       var   Dimensions (rank * sizeof_length)
 * var     var   Maximum dimensions (if flag set)
 * var     var   Permutation indices (obsolete)
 */
typedef struct {
    uint8_t     version;                /* Version (1) */
    uint8_t     rank;                   /* Number of dimensions */
    uint8_t     flags;                  /* Flags */
    uint8_t     reserved1;              /* Reserved */
    uint32_t    reserved2;              /* Reserved */
} hdf5_dataspace_msg_t;

/*===========================================================================*/
/*                         DATATYPE MESSAGE                                  */
/*===========================================================================*/

/**
 * @brief Datatype Message Header
 * 
 * La estructura varía según la clase del tipo.
 * 
 * Layout común:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       1     Class and version (low 4 bits = class, high 4 bits = version)
 * 1       3     Class bit field (varies by class)
 * 4       4     Size of datatype element
 * 8       var   Properties (varies by class)
 */
typedef struct {
    uint8_t     class_version;          /* Class (low 4 bits) + version (high 4 bits) */
    uint8_t     class_bits[3];          /* Class-specific bit field */
    uint32_t    size;                   /* Size of one element in bytes */
} hdf5_datatype_msg_t;

/**
 * @brief Fixed-Point (Integer) Type Properties
 */
typedef struct {
    uint16_t    bit_offset;             /* Bit offset of first significant bit */
    uint16_t    bit_precision;          /* Number of bits of precision */
} hdf5_dtype_fixed_props_t;

/**
 * @brief Floating-Point Type Properties
 */
typedef struct {
    uint16_t    bit_offset;             /* Bit offset of first significant bit */
    uint16_t    bit_precision;          /* Number of bits of precision */
    uint8_t     exponent_location;      /* Exponent bit position */
    uint8_t     exponent_size;          /* Size of exponent in bits */
    uint8_t     mantissa_location;      /* Mantissa bit position */
    uint8_t     mantissa_size;          /* Size of mantissa in bits */
    uint32_t    exponent_bias;          /* Exponent bias */
} hdf5_dtype_float_props_t;

/*===========================================================================*/
/*                         FILL VALUE MESSAGE                                */
/*===========================================================================*/

/**
 * @brief Fill Value Message (version 2)
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       1     Version (2)
 * 1       1     Space allocation time
 * 2       1     Fill value write time
 * 3       1     Fill value defined flag
 * 4       var   Size + fill value (if defined)
 */
typedef struct {
    uint8_t     version;                /* Version (2) */
    uint8_t     alloc_time;             /* Space allocation time */
    uint8_t     fill_time;              /* Fill value write time */
    uint8_t     defined;                /* Fill value defined flag */
} hdf5_fill_value_msg_v2_t;

/**
 * @brief Fill Value Message (version 3)
 */
typedef struct {
    uint8_t     version;                /* Version (3) */
    uint8_t     flags;                  /* Flags */
} hdf5_fill_value_msg_v3_t;

/*===========================================================================*/
/*                         DATA LAYOUT MESSAGE                               */
/*===========================================================================*/

/**
 * @brief Data Layout Message Header (version 3)
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       1     Version (3)
 * 1       1     Layout class
 * 2       var   Class-specific info
 */
typedef struct {
    uint8_t     version;                /* Version (3) */
    uint8_t     layout_class;           /* 0=compact, 1=contiguous, 2=chunked */
} hdf5_layout_msg_t;

/**
 * @brief Contiguous Layout Properties (version 3)
 */
typedef struct {
    uint64_t    address;                /* Address of raw data */
    uint64_t    size;                   /* Size of raw data */
} hdf5_layout_contiguous_t;

/**
 * @brief Compact Layout Properties
 */
typedef struct {
    uint16_t    size;                   /* Size of raw data */
    /* Followed by raw data */
} hdf5_layout_compact_t;

/*===========================================================================*/
/*                         SYMBOL TABLE MESSAGE                              */
/*===========================================================================*/

/**
 * @brief Symbol Table Message
 * 
 * Este mensaje aparece en object headers de grupos.
 * Apunta al B-tree y local heap del grupo.
 * 
 * Layout:
 * Offset  Size  Description
 * ------  ----  -----------
 * 0       8     B-tree address
 * 8       8     Local heap address
 */
typedef struct {
    uint64_t    btree_address;          /* Address of B-tree */
    uint64_t    heap_address;           /* Address of local heap */
} hdf5_symbol_table_msg_t;

/*===========================================================================*/
/*                         LINK INFO MESSAGE (v1.8+)                         */
/*===========================================================================*/

/**
 * @brief Link Info Message
 * 
 * Información sobre los links en un grupo (HDF5 1.8+).
 */
typedef struct {
    uint8_t     version;                /* Version (0) */
    uint8_t     flags;                  /* Flags */
} hdf5_link_info_msg_t;

/*===========================================================================*/
/*                         GROUP INFO MESSAGE (v1.8+)                        */
/*===========================================================================*/

/**
 * @brief Group Info Message
 */
typedef struct {
    uint8_t     version;                /* Version (0) */
    uint8_t     flags;                  /* Flags */
} hdf5_group_info_msg_t;

/*===========================================================================*/
/*                         OBJECT HEADER CONTINUATION                        */
/*===========================================================================*/

/**
 * @brief Object Header Continuation Message
 * 
 * Cuando un object header necesita más espacio, usa este mensaje
 * para apuntar a un bloque de continuación.
 */
typedef struct {
    uint64_t    continuation_address;   /* Address of continuation block */
    uint64_t    continuation_size;      /* Size of continuation block */
} hdf5_continuation_msg_t;

/*===========================================================================*/
/*                         ESTRUCTURAS DE TRABAJO (NO HDF5)                  */
/*===========================================================================*/

/**
 * @brief Estructura para rastrear el estado del archivo
 */
typedef struct {
    uint64_t    current_offset;         /* Current write position */
    uint64_t    eof_address;            /* End of file */
    uint64_t    root_object_header;     /* Root group object header address */
    uint64_t    root_btree;             /* Root group B-tree address */
    uint64_t    root_heap;              /* Root group local heap address */
} hdf5_file_state_t;

/**
 * @brief Información de un dataset
 */
typedef struct {
    uint8_t         rank;               /* Number of dimensions */
    uint64_t        dims[HDF5_MAX_DIMS];        /* Dimension sizes */
    uint64_t        max_dims[HDF5_MAX_DIMS];    /* Maximum dimension sizes */
    uint8_t         dtype_class;        /* Datatype class */
    uint32_t        dtype_size;         /* Size of one element */
    uint64_t        data_address;       /* Address of raw data */
    uint64_t        data_size;          /* Total size of raw data */
    uint64_t        object_header;      /* Object header address */
} hdf5_dataset_info_t;

/**
 * @brief Información de un grupo
 */
typedef struct {
    uint64_t        object_header;      /* Object header address */
    uint64_t        btree_address;      /* B-tree address */
    uint64_t        heap_address;       /* Local heap address */
    uint16_t        num_entries;        /* Number of entries */
    uint16_t        max_entries;        /* Maximum entries */
} hdf5_group_info_t;

/**
 * @brief Entry en el local heap tracking
 */
typedef struct {
    uint64_t        offset;             /* Offset in heap data */
    uint16_t        length;             /* Length of string including null */
} hdf5_heap_entry_t;

#pragma pack(pop)

/*===========================================================================*/
/*                         CONFIGURACIÓN DE CAPACIDADES                      */
/*===========================================================================*/

/**
 * @brief Máximo número de datasets por grupo
 */
#define HDF5_MAX_DATASETS_PER_GROUP     64

/**
 * @brief Máximo número de grupos
 */
#define HDF5_MAX_GROUPS                 32

/**
 * @brief Tamaño máximo del heap
 */
#define HDF5_MAX_HEAP_SIZE              4096

/**
 * @brief Tamaño del buffer de escritura
 */
#define HDF5_WRITE_BUFFER_SIZE          8192

#endif /* HDF5_MASTER_STRUCTS_H */