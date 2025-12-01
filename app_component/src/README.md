Empty application. Add your own sources.
# HDF5 Bare-Metal Writer Library

Una librería en C puro para crear archivos HDF5 válidos desde sistemas bare-metal, específicamente diseñada para **Zynq-7000 (Zybo-Z20)** con ARM Cortex-A9.

## 🎯 Características

- ✅ **Sin dependencias externas** - No requiere libhdf5, POSIX, ni stdio
- ✅ **Portable** - Funciona en bare-metal y también en PC para pruebas
- ✅ **HDF5 válido** - Archivos compatibles con h5py, MATLAB, HDFView
- ✅ **Formato v1.8** - Superblock v0, Object Headers v1, B-trees v1
- ✅ **Tipos soportados** - int8/16/32/64, uint8/16/32/64, float, double
- ✅ **Estructuras** - Grupos, datasets N-dimensionales
- ✅ **I/O abstracto** - Callback personalizable para cualquier backend

## 📁 Estructura del Proyecto

```
HDF5_Project/
├── HDF5_STRUC/                     # Definiciones del formato HDF5
│   ├── hdf5_types.h               # Tipos básicos portables
│   ├── hdf5_constants.h           # Magic numbers, signatures, offsets
│   └── hdf5_master_structs.h      # Estructuras binarias del formato
│
├── HDF5_LIB/                       # Implementación de la librería
│   ├── hdf5_io.c/h                # Capa de abstracción de I/O
│   ├── hdf5_utils.c/h             # Utilidades (memcpy, checksum, etc.)
│   ├── hdf5_superblock.c/h        # Superblock del archivo
│   ├── hdf5_heap.c/h              # Local Heap (nombres de objetos)
│   ├── hdf5_btree.c/h             # B-tree v1 para grupos
│   ├── hdf5_symbol_table.c/h      # Symbol Table entries
│   ├── hdf5_object_header.c/h     # Object Headers y messages
│   ├── hdf5_dataspace.c/h         # Dataspaces (forma de datos)
│   ├── hdf5_datatype.c/h          # Tipos de datos
│   ├── hdf5_dataset.c/h           # Datasets
│   ├── hdf5_group.c/h             # Grupos
│   └── hdf5_file.c/h              # API principal
│
├── main.c                          # Ejemplo de uso
├── Makefile                        # Build system
└── README.md                       # Este archivo
```

## 🚀 Compilación

### Para PC (pruebas)

```bash
make pc
./build/hdf5_baremetal_pc
```

### Para Zynq Bare-Metal

```bash
# Configurar rutas de Xilinx SDK
export XILINX_SDK=/opt/Xilinx/SDK/2019.1
export XILINX_BSP=./tu_bsp_path

make zynq
```

### Ejecutar test

```bash
make test
```

## 📝 Uso Básico

```c
#include "HDF5_LIB/hdf5_file.h"

/* Tu callback de escritura */
int32_t my_write(const void* buf, size_t size, uint64_t offset) {
    /* Escribir a SD card, memoria, etc. */
    return (int32_t)size;
}

int main(void) {
    hdf5_file_t file;
    int32_t temp_data[100];
    float accel_data[3] = {0.1f, 9.81f, -0.05f};
    
    /* Inicializar */
    hdf5_file_init(&file);
    hdf5_file_set_write_callback(&file, my_write);
    
    /* Crear estructura */
    int32_t grp = hdf5_file_create_group(&file, "/sensores");
    int32_t ds1 = hdf5_file_create_dataset_int32(&file, grp, "temp", 100);
    int32_t ds2 = hdf5_file_create_dataset_float(&file, grp, "accel", 3);
    
    /* Escribir datos */
    hdf5_file_write_dataset(&file, ds1, temp_data);
    hdf5_file_write_dataset(&file, ds2, accel_data);
    
    /* Cerrar */
    hdf5_file_close(&file);
    
    return 0;
}
```

## 🔧 API Detallada

### Inicialización

```c
hdf5_status_t hdf5_file_init(hdf5_file_t* file);
hdf5_status_t hdf5_file_set_write_callback(hdf5_file_t* file, hdf5_write_fn fn);
```

### Creación de Grupos

```c
int32_t hdf5_file_create_group(hdf5_file_t* file, const char* path);
```

### Creación de Datasets

```c
// Dataset 1D
int32_t hdf5_file_create_dataset_1d(hdf5_file_t* file, int32_t group_idx,
                                     const char* name, hdf5_type_id_t type,
                                     uint64_t count);

// Dataset N-dimensional
int32_t hdf5_file_create_dataset_nd(hdf5_file_t* file, int32_t group_idx,
                                     const char* name, hdf5_type_id_t type,
                                     uint8_t rank, const uint64_t* dims);

// Helpers
int32_t hdf5_file_create_dataset_int32(file, grp, name, count);
int32_t hdf5_file_create_dataset_float(file, grp, name, count);
int32_t hdf5_file_create_dataset_double(file, grp, name, count);
```

### Tipos de Datos Soportados

| ID | Tipo | Tamaño |
|----|------|--------|
| `HDF5_TYPE_INT8` | int8_t | 1 byte |
| `HDF5_TYPE_UINT8` | uint8_t | 1 byte |
| `HDF5_TYPE_INT16` | int16_t | 2 bytes |
| `HDF5_TYPE_UINT16` | uint16_t | 2 bytes |
| `HDF5_TYPE_INT32` | int32_t | 4 bytes |
| `HDF5_TYPE_UINT32` | uint32_t | 4 bytes |
| `HDF5_TYPE_INT64` | int64_t | 8 bytes |
| `HDF5_TYPE_UINT64` | uint64_t | 8 bytes |
| `HDF5_TYPE_FLOAT32` | float | 4 bytes |
| `HDF5_TYPE_FLOAT64` | double | 8 bytes |

### Escritura y Cierre

```c
hdf5_status_t hdf5_file_write_dataset(hdf5_file_t* file, int32_t idx, const void* data);
hdf5_status_t hdf5_file_close(hdf5_file_t* file);
uint64_t hdf5_file_get_size(const hdf5_file_t* file);
```

## 🔌 Integración con Zynq

### Ejemplo con FatFS (SD Card)

```c
#include "ff.h"

static FIL g_file;

int32_t sd_write_callback(const void* buf, size_t size, uint64_t offset) {
    UINT written;
    
    if (f_lseek(&g_file, offset) != FR_OK) return -1;
    if (f_write(&g_file, buf, size, &written) != FR_OK) return -1;
    
    return (int32_t)written;
}

void create_hdf5_on_sd(void) {
    hdf5_file_t hdf;
    
    f_open(&g_file, "0:/data.h5", FA_CREATE_ALWAYS | FA_WRITE);
    
    hdf5_file_init(&hdf);
    hdf5_file_set_write_callback(&hdf, sd_write_callback);
    
    /* ... crear datasets y escribir ... */
    
    hdf5_file_close(&hdf);
    f_close(&g_file);
}
```

### Ejemplo con Buffer en Memoria

```c
static uint8_t hdf_buffer[512 * 1024];  /* 512KB */
static size_t hdf_size = 0;

int32_t mem_write_callback(const void* buf, size_t size, uint64_t offset) {
    if (offset + size > sizeof(hdf_buffer)) return -1;
    
    memcpy(hdf_buffer + offset, buf, size);
    if (offset + size > hdf_size) hdf_size = offset + size;
    
    return (int32_t)size;
}
```

## ✅ Verificación del Archivo

### Con h5dump (HDF5 tools)

```bash
h5dump output.h5
h5dump -H output.h5  # Solo headers
```

### Con Python h5py

```python
import h5py

with h5py.File('output.h5', 'r') as f:
    print(f.keys())                    # Grupos
    print(f['/sensores/temp'][:])      # Datos
    print(f['/sensores/accel'][:])
```

### Con MATLAB

```matlab
h5disp('output.h5')
data = h5read('output.h5', '/sensores/temp');
```

## 📊 Formato HDF5 Implementado

```
┌─────────────────────────────────────────┐
│          SUPERBLOCK (v0)                │
│  - Signature: 89 48 44 46 0D 0A 1A 0A   │
│  - Root Group Symbol Table Entry        │
├─────────────────────────────────────────┤
│          ROOT GROUP                     │
│  - Object Header                        │
│  - B-tree → Symbol Table Node           │
│  - Local Heap (nombres)                 │
├─────────────────────────────────────────┤
│          SUBGROPOS                      │
│  - Object Header + B-tree + Heap        │
├─────────────────────────────────────────┤
│          DATASETS                       │
│  - Object Header:                       │
│    * Dataspace message                  │
│    * Datatype message                   │
│    * Fill Value message                 │
│    * Layout message (contiguous)        │
│  - Raw Data                             │
└─────────────────────────────────────────┘
```

## ⚠️ Limitaciones Actuales

1. **Un nivel de grupos** - `/grupo/dataset` funciona, `/a/b/c/dataset` requiere extensión
2. **Layout contiguous** - No soporta chunked datasets (para datos muy grandes)
3. **Sin compresión** - Los datos se almacenan sin comprimir
4. **Sin atributos** - No soporta atributos en objetos
5. **Sin extensión** - Datasets de tamaño fijo (no extensibles)

## 🛠️ Extensiones Futuras

Para agregar soporte de:

- **Datasets chunked**: Modificar `hdf5_object_header.c` para layout chunked
- **Compresión**: Agregar filter pipeline message
- **Atributos**: Agregar attribute message al object header
- **Grupos anidados**: Extender `hdf5_file.c` para parsing de paths

## 📄 Licencia

Este código es de dominio público para uso educativo e industrial.

## 🔗 Referencias

- [HDF5 File Format Specification](https://docs.hdfgroup.org/hdf5/develop/_f_m_t3.html)
- [HDF Group Documentation](https://www.hdfgroup.org/solutions/hdf5/)
- [Zynq-7000 Technical Reference Manual](https://www.xilinx.com/support/documentation/user_guides/ug585-Zynq-7000-TRM.pdf)