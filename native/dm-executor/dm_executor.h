/* MAP-14 — Native Device Mapper Executor, MOCK BACKEND ONLY. C99. NO HALIUM.
 * Validated mapping (MAP-13/MAP-08) → DM op plan → backend (MOCK ONLY) → verify → cleanup.
 * Tidak ada ioctl DM; tidak ada `/dev/mapper/control`; tidak ada `dmsetup`/`mknod`/`losetup`; tidak ada production backend;
 * tidak ada block read/write; tidak ada mount; tidak ada UTROOT; tidak ada global state. */
#ifndef NATIVE_DM_EXECUTOR_H
#define NATIVE_DM_EXECUTOR_H

#include <stddef.h>
#include <stdint.h>
#include "dm_table.h"

#ifdef __cplusplus
extern "C" {
#endif

/* operasi DM (semantik Linux dm-ioctl; lihat UAPI `dm-ioctl.h`; TIDAK dieksekusi di MAP-14) */
typedef enum {
    DMX_OP_CREATE,            /* DM_DEV_CREATE */
    DMX_OP_TABLE_LOAD,        /* DM_TABLE_LOAD → inactive slot; no suspend needed */
    DMX_OP_RESUME,            /* DM_DEV_SUSPEND_CMD + flag CLEAR → inactive→active + resume */
    DMX_OP_STATUS_VERIFY,     /* DM_DEV_STATUS (active) */
    DMX_OP_SUSPEND,           /* DM_DEV_SUSPEND_CMD + DM_SUSPEND_FLAG */
    DMX_OP_REMOVE             /* DM_DEV_REMOVE */
} dmx_op_t;

typedef enum { DMX_SUSPEND_FLAG=0x2 } dmx_flag_t; /* DM_SUSPEND_FLAG=1<<1; clear→resume */

/* status pipeline MAP-13 */
typedef enum { DMX_PIPE_SUCCESS=0 } dmx_pipe_status_t; /* NLP_SUCCESS */

typedef enum {
    DMX_OK=0, DMX_ERR_INPUT, DMX_ERR_EMPTY, DMX_ERR_COUNT, DMX_ERR_NAME, DMX_ERR_SOURCE,
    DMX_ERR_TARGET, DMX_ERR_RANGE, DMX_ERR_OVERFLOW, DMX_ERR_DUP, DMX_ERR_OVERLAP, DMX_ERR_NOT_VALIDATED,
    DMX_ERR_SERIALIZE, DMX_ERR_BUFFER, DMX_ERR_BACKEND, DMX_ERR_STATUS_VERIFY, DMX_ERR_CLEANUP, DMX_ERR_STATE
} dmx_status_t;

/* mock backend records sequence; simulates error at stage; no real device. */
typedef struct {
    dmx_op_t op;                 /* op requested */
    char name[DMX_NAME_MAX];     /* mapping name (empty for create/remove by id?) */
    uint64_t mock_id;            /* id mock */
    size_t mapping_index;        /* which mapping (for table load) */
    char table[512];             /* dm-linear text bila table load */
    int simulate_error;          /* backend returns error */
    int called;                  /* invoked */
} dmx_mock_event_t;

typedef int (*dmx_backend_fn)(void *ctx, dmx_mock_event_t *ev);   /* return 0 ok, nonzero error; read-only mock */

typedef struct {
    dmx_backend_fn backend; void *ctx;
    /* recorded ops (caller buffer) */
    dmx_mock_event_t *log; size_t log_cap; size_t log_len;
    uint64_t next_mock_id;
} dmx_mock_t;

/* hasil satu eksekusi mapping-set */
typedef struct {
    dmx_status_t status;
    dmx_status_t cleanup_status;   /* error cleanup terpisah; tidak disembunyikan */
    size_t mappings_total;
    size_t mappings_done;          /* yang sempat mock-created */
    size_t mappings_removed;       /* cleanup remove */
    int any_created;
    int active_left;               /* mock mapping aktif tersisa (harus 0) */
} dmx_result_t;

/* validasi mapping-set + render + plan + execute MOCK. `pipeline_status` harus DMX_PIPE_SUCCESS. no global state. */
dmx_status_t dmx_execute(dmx_mock_t *mock,
                         const dmx_mapping_t *maps, size_t num_maps,
                         int pipeline_status,
                         dmx_result_t *out);

const char *dmx_status_str(dmx_status_t st);
const char *dmx_op_str(dmx_op_t op);

#ifdef __cplusplus
}
#endif
#endif
