/* MAP-16 synthetic UTROOT discovery tests. NO block; no mount; no fs write; no runtime. */
#include "../utroot_discovery.h"
#include <stdio.h>
#include <string.h>

static int g_pass=0,g_fail=0;
#define CHECK(c,n) do{if(c)g_pass++;else{g_fail++;printf("FAIL %s\n",n);}}while(0)

static utd_candidate_t mk(const char *name,uint32_t M,uint32_t m,uint64_t sz,const char *fstype,const char *label,utd_class_t klass){
    utd_candidate_t c; memset(&c,0,sizeof c); snprintf(c.device_name,UTD_NAME_MAX,"%s",name); c.major=M;c.minor=m;c.has_id=1;c.size_bytes=sz;c.read_only=-1;c.klass=klass;c.device_matches=1;c.fs_metadata_ok=1; snprintf(c.fs_type,UTD_NAME_MAX,"%s",fstype); snprintf(c.fs_label,UTD_NAME_MAX,"%s",label); c.has_uuid=0; c.candidate_error=UTD_OK; return c;
}
static utd_status_t scan1(utd_candidate_t c){ utd_result_t r; memset(&r,0,sizeof r); utd_status_t s=utd_scan(&c,1,&r); return s; }

int main(void){
    utd_result_t r;

    /* consts */
    CHECK(!strcmp(UTD_LABEL,"UTROOT") && !strcmp(UTD_FSTYPE,"ext4"),"label+fstype");

    /* 1. one ext4 UTROOT */
    { utd_candidate_t c=mk("vda3",253,3,1073741824,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); memset(&r,0,sizeof r); CHECK(utd_scan(&c,1,&r)==UTD_OK,"one UTROOT"); CHECK(r.num_valid_utroot==1 && r.chosen_valid && !strcmp(r.chosen.fs_label,UTD_LABEL) && !strcmp(r.chosen.fs_type,UTD_FSTYPE),"chosen"); CHECK(r.num_seen==1,"seen"); }
    /* 2/3 uuid present / absent */
    { utd_candidate_t c=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); snprintf(c.fs_uuid,UTD_UUID_MAX,"123e4567-e89b-12d3-a456-426614174000"); c.has_uuid=1; CHECK(scan1(c)==UTD_OK,"uuid present"); c.has_uuid=0; c.fs_uuid[0]=0; CHECK(scan1(c)==UTD_OK,"uuid absent"); }
    /* 20 uuid invalid if provided */
    { utd_candidate_t c=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); snprintf(c.fs_uuid,UTD_UUID_MAX,"bad uuid x"); c.has_uuid=1; CHECK(scan1(c)==UTD_INVALID_DEVICE,"uuid invalid"); }
    /* 4 no candidate */
    { utd_candidate_t none[1]; memset(none,0,sizeof none); memset(&r,0,sizeof r); CHECK(utd_scan(none,0,&r)==UTD_NOT_FOUND,"no candidate"); }
    /* 5 wrong label */ { utd_candidate_t c=mk("vda3",253,3,100,UTD_FSTYPE,"pmOS_root",UTD_CLASS_BLOCK); CHECK(scan1(c)!=UTD_OK,"wrong label"); }
    /* 6 wrong fs */ { utd_candidate_t c=mk("vda3",253,3,100,"exfat",UTD_LABEL,UTD_CLASS_BLOCK); CHECK(scan1(c)==UTD_UNSUPPORTED_FS,"unsupported fs"); }
    /* 7 metadata unavailable */ { utd_candidate_t c=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); c.fs_metadata_ok=0; CHECK(scan1(c)==UTD_METADATA_UNAVAILABLE,"metadata unavailable"); }
    /* 8 invalid device id */ { utd_candidate_t c=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); c.has_id=0; CHECK(scan1(c)!=UTD_OK,"identity unavailable"); c.has_id=1; snprintf(c.device_name,UTD_NAME_MAX,"bad name"); CHECK(scan1(c)==UTD_INVALID_DEVICE,"invalid name"); }
    /* 9 size zero */ { utd_candidate_t c=mk("vda3",253,3,0,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); CHECK(scan1(c)==UTD_INVALID_DEVICE,"size zero"); }
    /* 10 permission */ { utd_candidate_t c=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); c.candidate_error=UTD_PERMISSION; memset(&r,0,sizeof r); CHECK(utd_scan(&c,1,&r)==UTD_PERMISSION,"permission not collapsed"); }
    /* 11 io error */ { utd_candidate_t c=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); c.candidate_error=UTD_IO_ERROR; memset(&r,0,sizeof r); CHECK(utd_scan(&c,1,&r)==UTD_IO_ERROR,"io error not collapsed"); }
    /* 12 two UTROOT */ { utd_candidate_t arr[2]; arr[0]=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); arr[1]=mk("vdb3",253,19,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); memset(&r,0,sizeof r); CHECK(utd_scan(arr,2,&r)==UTD_AMBIGUOUS,"two utroot"); CHECK(r.num_valid_utroot==2 && !r.chosen_valid,"ambiguous no pick"); }
    /* duplicate identity → counted once */ { utd_candidate_t arr[2]; arr[0]=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); arr[1]=arr[0]; memset(&r,0,sizeof r); CHECK(utd_scan(arr,2,&r)==UTD_OK,"duplicate identity counted once"); CHECK(r.num_valid_utroot==1,"distinct==1"); }
    /* 14-18 forbidden classes */
    { utd_candidate_t c=mk("userdata",259,15,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_USERDATA); CHECK(scan1(c)==UTD_INVALID_DEVICE,"userdata rejected"); }
    { utd_candidate_t c=mk("mmcblk1",179,32,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_MICROSD); CHECK(scan1(c)==UTD_INVALID_DEVICE,"microsd rejected"); }
    { utd_candidate_t c=mk("loop0",7,0,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_LOOP); CHECK(scan1(c)==UTD_INVALID_DEVICE,"loop rejected"); }
    { utd_candidate_t c=mk("ubuntu.img",0,0,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_UBUNTU_IMG); CHECK(scan1(c)==UTD_INVALID_DEVICE,"ubuntu.img rejected"); }
    { utd_candidate_t c=mk("system",259,1,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_ANDROID_LOGICAL); CHECK(scan1(c)==UTD_INVALID_DEVICE,"android logical not utroot"); }
    /* not fallback */ { utd_candidate_t c=mk("userdata",259,15,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_USERDATA); memset(&r,0,sizeof r); CHECK(utd_scan(&c,1,&r)!=UTD_OK && !r.chosen_valid,"no fallback"); }
    /* 21 device mismatch */ { utd_candidate_t c=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); c.device_matches=0; CHECK(scan1(c)==UTD_CANDIDATE_MISMATCH,"mismatch"); }
    /* 22 empty path is ok (not required) ; path no invention */ { utd_candidate_t c=mk("vda3",253,3,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); CHECK(scan1(c)==UTD_OK,"path not assumed"); }
    /* not require specific kernel name */ { utd_candidate_t c=mk("zzz",1,2,100,UTD_FSTYPE,UTD_LABEL,UTD_CLASS_BLOCK); CHECK(scan1(c)==UTD_OK,"kernel name not assumed"); }
    /* 24 duplicate identity */ /* covered */
    /* no mount/write/open not API */
    printf("PASS=%d FAIL=%d\n",g_pass,g_fail); return g_fail?1:0;
}
