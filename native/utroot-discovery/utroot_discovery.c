#include "utroot_discovery.h"
#include <string.h>

static int name_ok(const char *s,size_t maxlen){ if(!s||!s[0]) return 0; size_t n=strlen(s); if(n>=maxlen) return 0; for(size_t i=0;i<n;i++){ unsigned char c=(unsigned char)s[i]; if(c<0x20||c==0x7f||c=='/'||c=='\\'||c==' ') return 0; } return 1; }

/* forbidden class kandidat (explicit reject; no fallback) */
static int klass_forbidden(utd_class_t k){
    return k==UTD_CLASS_USERDATA || k==UTD_CLASS_MICROSD || k==UTD_CLASS_LOOP || k==UTD_CLASS_UBUNTU_IMG || k==UTD_CLASS_ANDROID_LOGICAL;
}

utd_status_t utd_validate_candidate(const utd_candidate_t *cand){
    if(!cand) return UTD_INVALID_INPUT;
    if(cand->candidate_error!=UTD_OK && cand->candidate_error!=UTD_NOT_FOUND) return cand->candidate_error; /* preserve cause */
    /* identitas */
    if(!cand->has_id) return UTD_METADATA_UNAVAILABLE;                  /* identity unavailable */
    if(!name_ok(cand->device_name,UTD_NAME_MAX)) return UTD_INVALID_DEVICE;
    if(!cand->device_matches) return UTD_CANDIDATE_MISMATCH;
    if(cand->size_bytes==0) return UTD_INVALID_DEVICE;                  /* size nonzero */
    /* kelas forbidden; no fallback; no `userdata`;no microSD;no loop;no ubuntu.img;no Android logical-as-UTROOT */
    if(klass_forbidden(cand->klass)) return UTD_INVALID_DEVICE;
    if(cand->klass==UTD_CLASS_UNKNOWN) return UTD_INVALID_DEVICE;
    /* device path bila diberikan: non-empty safe; tidak diasumsikan; dari provider tervalidasi */
    if(cand->device_path[0] && strlen(cand->device_path)>=UTD_PATH_MAX) return UTD_INVALID_DEVICE;
    /* filesystem metadata inspection berhasil & lengkap */
    if(!cand->fs_metadata_ok) return UTD_METADATA_UNAVAILABLE;
    /* type ext4 */
    if(strcmp(cand->fs_type,UTD_FSTYPE)!=0) return UTD_UNSUPPORTED_FS;
    /* label UTROOT */
    if(strcmp(cand->fs_label,UTD_LABEL)!=0) return UTD_WRONG_LABEL;
    /* uuid opsional; bila has_uuid, format safe (no invent; reject invalid) */
    if(cand->has_uuid){
        if(!name_ok(cand->fs_uuid,UTD_UUID_MAX)) return UTD_INVALID_DEVICE;  /* invalid uuid */
    }
    return UTD_OK;
}

utd_status_t utd_scan(const utd_candidate_t *cands, size_t num_cands, utd_result_t *out){
    if(!out) return UTD_INVALID_INPUT;
    memset(out,0,sizeof *out); out->status=UTD_NOT_FOUND; out->candidate_error=UTD_NOT_FOUND;
    if(!cands && num_cands){ out->status=UTD_INVALID_INPUT; return out->status; }

    size_t num_seen=num_cands;
    /* gather distinct valid UTROOT candidates (identity dedup) */
    size_t distinct=0; utd_status_t last=UTD_NOT_FOUND;
    /* first pass: track precise error cause (not collapse permission/IO/metadata into NOT_FOUND) */
    utd_status_t cause=UTD_NOT_FOUND;
    for(size_t i=0;i<num_cands;i++){ utd_status_t s=utd_validate_candidate(&cands[i]); if(s!=UTD_OK){ last=s; if(cause==UTD_NOT_FOUND || s!=UTD_WRONG_LABEL) cause=s; } }
    (void)last;

    /* distinct valid identities */
    for(size_t i=0;i<num_cands;i++){ if(utd_validate_candidate(&cands[i])!=UTD_OK) continue;
        int dup=0; for(size_t j=0;j<i;j++){ if(utd_validate_candidate(&cands[j])!=UTD_OK) continue; if(cands[j].major==cands[i].major&&cands[j].minor==cands[i].minor&&!strcmp(cands[j].device_name,cands[i].device_name)) dup=1; }
        if(!dup) distinct++; }

    out->num_seen=num_seen; out->num_valid_utroot=distinct;
    if(distinct==1){ for(size_t i=0;i<num_cands;i++){ if(utd_validate_candidate(&cands[i])==UTD_OK){ out->chosen=cands[i]; out->chosen_valid=1; break; } } out->status=UTD_OK; }
    else if(distinct==0){
        out->status = (num_cands==0) ? UTD_NOT_FOUND : cause;
        if(out->status==UTD_NOT_FOUND) out->status=UTD_NOT_FOUND;
        /* permission/IO/metadata/mismatch/invalid not collapsed to NOT_FOUND */
        out->candidate_error=out->status;
    } else { out->status=UTD_AMBIGUOUS; out->chosen_valid=0; out->candidate_error=UTD_AMBIGUOUS; }
    return out->status;
}

const char *utd_status_str(utd_status_t st){
    switch(st){ case UTD_OK:return "FOUND"; case UTD_NOT_FOUND:return "NOT_FOUND"; case UTD_AMBIGUOUS:return "AMBIGUOUS"; case UTD_INVALID_INPUT:return "INVALID_INPUT"; case UTD_METADATA_UNAVAILABLE:return "METADATA_UNAVAILABLE"; case UTD_PERMISSION:return "PERMISSION"; case UTD_IO_ERROR:return "IO_ERROR"; case UTD_UNSUPPORTED_FS:return "UNSUPPORTED_FS"; case UTD_WRONG_LABEL:return "WRONG_LABEL"; case UTD_CANDIDATE_MISMATCH:return "CANDIDATE_MISMATCH"; case UTD_INVALID_DEVICE:return "INVALID_DEVICE"; case UTD_ERROR:return "ERROR"; default:return "UNKNOWN"; }
}
