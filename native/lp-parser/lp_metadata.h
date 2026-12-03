/* Native LP Metadata parser — LP Metadata 10.0, no Android/Halium/liblp dependency.
 * READ-ONLY. Hanya menghasilkan mapping SPECIFICATION; tidak menyentuh Device Mapper. */
#ifndef LP_METADATA_H
#define LP_METADATA_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* LP format constants (Android Dynamic Partitions; diverifikasi dari artefak sweet + checksum) */
#define LP_GEOMETRY_MAGIC       0x616c4467u /* 'gDla' */
#define LP_METADATA_MAGIC       0x414c5030u /* '0PLA' */
#define LP_GEOMETRY_SIZE        52u
#define LP_METADATA_HEADER_SIZE 128u
#define LP_METADATA_VERSION_MAJOR 10u
#define LP_METADATA_VERSION_MINOR 0u
#define LP_SECTOR_SIZE          512u       /* satuan sektor extent / dm-linear */
#define LP_NAME_MAX             36u
#define LP_PRIMARY_GEOMETRY_OFFSET 4096u
#define LP_BACKUP_GEOMETRY_OFFSET  8192u
#define LP_METADATA_REGION_OFFSET 12288u

/* tipe extent */
#define LP_TARGET_TYPE_LINEAR   0u
#define LP_TARGET_TYPE_ZERO     1u

/* atribut partition */
#define LP_PARTITION_ATTR_READONLY 0x1u

/* batas keras (fail-closed) */
#define LP_MAX_PARTITIONS  256u
#define LP_MAX_EXTENTS     8192u
#define LP_MAX_GROUPS      64u
#define LP_MAX_BLOCK_DEVICES 16u
#define LP_MAX_NAME        36u

/* Reader callback read-only. Return 0 ok, non-zero error. */
typedef int (*lp_read_fn)(void *ctx, uint64_t offset, void *buf, size_t len);

typedef struct {
    lp_read_fn read;
    void *ctx;
    uint64_t size;              /* ukuran source (mis. super image logis), read-only */
} lp_reader_t;

typedef enum {
    LP_OK = 0,
    LP_ERR_NULL,
    LP_ERR_READ,                /* reader gagal */
    LP_ERR_MAGIC,
    LP_ERR_GEOMETRY_SIZE,
    LP_ERR_GEOMETRY_CHECKSUM,
    LP_ERR_GEOMETRY_INCONSISTENT,
    LP_ERR_METADATA_MAX_SIZE,
    LP_ERR_SLOT_COUNT,
    LP_ERR_LOGICAL_BLOCK_SIZE,
    LP_ERR_BOUNDS,              /* offset/size keluar batas */
    LP_ERR_HEADER_SIZE,
    LP_ERR_HEADER_CHECKSUM,
    LP_ERR_TABLES_CHECKSUM,
    LP_ERR_VERSION,             /* major/minor tak didukung */
    LP_ERR_TABLE_DESCRIPTOR,    /* offset/count/entry_size invalid */
    LP_ERR_OVERFLOW,            /* integer overflow */
    LP_ERR_REFERENCE,           /* extent/group/blockdev index invalid */
    LP_ERR_EXTENT_TYPE,         /* tipe tak didukung */
    LP_ERR_EXTENT_RANGE,        /* keluar dari ukuran block device */
    LP_ERR_PARTITION_SIZE,      /* ukuran tak konsisten dengan extents */
    LP_ERR_OVERLAP,             /* overlap extent tak diizinkan */
    LP_ERR_NO_VALID_METADATA,   /* tak ada copy valid */
    LP_ERR_AMBIGUOUS_METADATA,  /* dua copy valid tapi berbeda */
    LP_ERR_ATTRIBUTE,           /* atribut/flag tak didukung */
    LP_ERR_BUFFER_TOO_SMALL
} lp_status_t;

/* salinan metadata terpilih */
typedef enum {
    LP_COPY_NONE = 0,
    LP_COPY_PRIMARY,
    LP_COPY_BACKUP,
    LP_COPY_BOTH_IDENTICAL
} lp_copy_kind_t;

typedef struct {
    uint32_t metadata_max_size;
    uint32_t metadata_slot_count;
    uint32_t logical_block_size;
} lp_geometry_t;

typedef struct {
    uint32_t major_version;
    uint32_t minor_version;
    uint32_t header_size;
    uint32_t tables_size;
    uint32_t flags;
} lp_header_info_t;

typedef struct {
    char name[LP_NAME_MAX + 1];
    uint32_t attributes;
    uint32_t first_extent_index;
    uint32_t num_extents;
    uint32_t group_index;
    uint64_t size_bytes;
    uint64_t size_sectors;      /* dalam satuan LP_SECTOR_SIZE */
    uint32_t metadata_slot;     /* slot metadata yang dipakai */
} lp_partition_out_t;

typedef struct {
    uint32_t target_type;       /* LP_TARGET_TYPE_LINEAR ... */
    uint64_t num_sectors;       /* panjang (LP_SECTOR_SIZE) */
    uint64_t logical_start_sector;
    uint32_t target_source;     /* indeks block device */
    uint64_t target_data;       /* offset sumber (LP_SECTOR_SIZE) */
    uint64_t target_data_blocks;/* untuk LINEAR: offset sumber (512s) */
} lp_extent_out_t;

/* Mapping SPECIFICATION dm-linear konseptual; BUKAN operasi Device Mapper. */
typedef struct {
    char partition_name[LP_NAME_MAX + 1];
    uint64_t size_bytes;
    uint64_t size_sectors;
    uint64_t logical_start_sector;
    uint32_t target_type;
    uint32_t target_source;     /* indeks block device; path runtime TIDAK ditentukan */
    char source_block_device[LP_NAME_MAX + 1]; /* nama dari LpMetadataBlockDevice, mis. "super"; path runtime UNPROVEN */
    uint64_t source_offset_sectors; /* target_data (512s) */
    uint64_t source_offset_bytes;
    uint64_t length_sectors;
    uint32_t attributes;        /* LP_PARTITION_ATTR_READONLY ... */
    uint32_t metadata_slot;
    uint32_t validated;         /* 1 bila seluruh validasi lulus */
} lp_dm_linear_spec_t;

typedef struct {
    char name[LP_NAME_MAX + 1];
    uint32_t flags;
    uint64_t maximum_size;
} lp_group_out_t;

typedef struct {
    uint64_t first_logical_sector;
    uint32_t alignment;
    uint32_t alignment_offset;
    uint64_t size;
    char partition_name[LP_NAME_MAX + 1];
    uint32_t flags;
} lp_block_device_out_t;

typedef struct {
    lp_geometry_t geometry;
    lp_header_info_t header;
    lp_copy_kind_t copy_kind;
    uint32_t metadata_slot;     /* slot yang dipilih */
    uint32_t degraded;          /* 1 bila hanya satu copy valid */
    uint32_t num_partitions;
    uint32_t num_extents;
    uint32_t num_groups;
    uint32_t num_block_devices;
    lp_partition_out_t *partitions;         /* buffer caller */
    lp_extent_out_t *extents;               /* buffer caller */
    lp_group_out_t *groups;                 /* buffer caller */
    lp_block_device_out_t *block_devices;   /* buffer caller */
    /* mapping output */
    uint32_t num_mappings;
    lp_dm_linear_spec_t *mappings;          /* buffer caller */
} lp_result_t;

/* Caller menyediakan buffer. Kapasitas dalam jumlah elemen. */
typedef struct {
    lp_partition_out_t *partitions; uint32_t partitions_cap;
    lp_extent_out_t *extents;       uint32_t extents_cap;
    lp_group_out_t *groups;         uint32_t groups_cap;
    lp_block_device_out_t *block_devices; uint32_t block_devices_cap;
    lp_dm_linear_spec_t *mappings;  uint32_t mappings_cap;
} lp_buffers_t;

/* Parse + validasi + bangun mapping spec. FAIL-CLOSED: saat LP_OK, semua output lengkap; saat error, num_mappings=0. */
lp_status_t lp_parse_and_map(const lp_reader_t *reader, const lp_buffers_t *bufs, lp_result_t *out);

const char *lp_status_str(lp_status_t st);

#ifdef __cplusplus
}
#endif
#endif
