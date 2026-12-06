#!/usr/bin/env python3
# gpt-esp-create — OFFLINE ONLY. Refuses /dev. Creates/reads GPT ESP on an IMAGE FILE copy.
# GPT rev1.0, 4K sectors, type C12A7328-F81F-11D2-BA4B-00A0C93EC93B. CRC32. No mknod. docs/00.
import sys,os,struct,uuid,zlib,shutil
ESP_GUID=uuid.UUID('C12A7328-F81F-11D2-BA4B-00A0C93EC93B').bytes_le
SEC=4096

def u32(b,o): return struct.unpack_from('<I',b,o)[0]
def u64(b,o): return struct.unpack_from('<Q',b,o)[0]
def p32(v): return struct.pack('<I',v&0xffffffff)
def p64(v): return struct.pack('<Q',v&0xffffffffffffffff)

def crc(b): return zlib.crc32(b)&0xffffffff

def hdr_pack(h,crc_zero=True):
    h=bytearray(h)
    if crc_zero: h[16:20]=b'\0'*4
    return bytes(h)

def read_hdr(img,sec,lba):
    img.seek(lba*sec); h=bytearray(img.read(sec))[:512]
    if h[:8]!=b'EFI PART': raise SystemExit('STOP not EFI PART lba=%d'%lba)
    hs=u32(h,12); es=u32(h,84); n=u32(h,80); stored=u32(h,16)
    calc=crc(hdr_pack(h[:hs],True))
    if calc!=stored: raise SystemExit('STOP header CRC mismatch lba=%d'%lba)
    return h,hs,es,n,stored

def read_entries(img,sec,h):
    pl=u64(h,72); es=u32(h,84); n=u32(h,80); lbas=(n*es+sec-1)//sec
    img.seek(pl*sec); ents=bytearray(img.read(n*es))
    if len(ents)<n*es: raise SystemExit('STOP entries truncated')
    stored=u32(h,88); calc=crc(bytes(ents))
    if calc!=stored: raise SystemExit('STOP entries CRC mismatch')
    return ents,lbas

def parse_entries(ents,es):
    out=[]
    for i in range(len(ents)//es):
        e=ents[i*es:(i+1)*es]
        if uuid.UUID(bytes_le=bytes(e[0:16])).int==0: continue
        out.append({'idx':i,'type':str(uuid.UUID(bytes_le=bytes(e[0:16]))),'guid':str(uuid.UUID(bytes_le=bytes(e[16:32]))),
                    'first':u64(e,32),'last':u64(e,40),'attrs':u64(e,48),'name':bytes(e[56:128]).decode('utf-16-le','ignore').rstrip('\0')})
    return out

def write_hdr(img,sec,h,lba):
    h=bytearray(h); h[16:20]=b'\0'*4; h[16:20]=p32(crc(bytes(h[:u32(h,12)])))
    img.seek(lba*sec); img.write(bytes(h[:512]).ljust(sec,b'\0'))

def create(image,first,num,name,guid,backup_dir,dry):
    if image.startswith('/dev'): raise SystemExit('STOP refuse device')
    if not os.path.isfile(image): raise SystemExit('STOP image missing')
    sec=SEC; sz=os.path.getsize(image); tot=sz//sec
    if tot<=0: raise SystemExit('STOP empty image')
    if num!=16384: raise SystemExit('STOP ESP not 64MiB(16384)')
    if first<1 or first%1: raise SystemExit('STOP first')
    last=first+num-1
    with open(image,'r+b') as img:
        ph,hs,es,n,_=read_hdr(img,sec,1)
        bh,_,_,_,_=read_hdr(img,sec,u64(ph,32))
        first_usable=u64(ph,40); last_usable=u64(ph,48); alt=u64(ph,32); plba=u64(ph,72)
        prim_ents,plbas=read_entries(img,sec,ph); back_ents,blbas=read_entries(img,sec,bh)
        if bytes(prim_ents)!=bytes(back_ents): raise SystemExit('STOP primary/backup entries differ')
        parts=parse_entries(prim_ents,es)
        # geometry
        if first<first_usable or last>last_usable: raise SystemExit('STOP outside usable LBA')
        if first>last or last>=alt-blbas: raise SystemExit('STOP overlaps backup/header')
        if last-first+1!=num: raise SystemExit('STOP size')
        for p in parts:
            if not (last<p['first'] or first>p['last']): raise SystemExit('STOP overlap %s'%p['name'])
            if p['type'].lower()==str(ESP_GUID).lower() and p['name']==name: raise SystemExit('STOP ESP exists')
        used={p['idx'] for p in parts}
        slot=next((i for i in range(n) if i not in used),None)
        if slot is None: raise SystemExit('STOP no free GPT entry')
        # preserve other partitions bytes exactly
        others_before=bytearray(prim_ents)
        ent=bytearray(es); ent[0:16]=ESP_GUID; ent[16:32]=uuid.uuid4().bytes_le
        ent[32:40]=p64(first); ent[40:48]=p64(last); ent[48:56]=p64(0)
        ent[56:128]=name.encode('utf-16-le')[:72].ljust(72,b'\0')
        prim=bytearray(prim_ents); prim[slot*es:(slot+1)*es]=ent
        # verify others unchanged
        for i in range(n):
            if i==slot: continue
            if prim[i*es:(i+1)*es]!=others_before[i*es:(i+1)*es]: raise SystemExit('STOP other partition changed')
        ec=crc(bytes(prim));
        if dry:
            print('DRY_RUN', {'slot':slot,'first':first,'last':last,'num':num,'esp_guid':str(ESP_GUID),'name':name,'entries_crc':hex(ec),'not_written':True}); return
        # backup BEFORE modify
        os.makedirs(backup_dir,exist_ok=True)
        with open(image,'rb') as s:
            shutil.copyfileobj(s, open(os.path.join(backup_dir,'full-image-before.bin'),'wb'))
        for nm,data in [('primary-header.bin',bytes(ph)),('backup-header.bin',bytes(bh)),('primary-entries.bin',bytes(prim_ents)),('backup-entries.bin',bytes(back_ents))]:
            open(os.path.join(backup_dir,nm),'wb').write(data)
        # write entries primary+backup; write headers; preserve other partitions
        img.seek(plba*sec); img.write(bytes(prim))
        img.seek((alt-blbas)*sec); img.write(bytes(prim))
        # primary header
        ph[88:92]=p32(ec); write_hdr(img,sec,ph,1)
        # backup header my/alt swap
        bh=bytearray(bh); bh[24:32]=p64(alt); bh[32:40]=p64(1); bh[72:80]=p64(alt-blbas); bh[88:92]=p32(ec)
        write_hdr(img,sec,bh,alt)
        img.flush()
    print('CREATED', {'slot':slot,'first':first,'last':last,'num':num,'name':name,'entries_crc':hex(ec),'backup_dir':backup_dir})

def verify(image):
    sec=SEC
    with open(image,'rb') as img:
        ph,hs,es,n,_=read_hdr(img,sec,1); bh,_,_,_,_=read_hdr(img,sec,u64(ph,32))
        pe,_=read_entries(img,sec,ph); be,_=read_entries(img,sec,bh)
        if bytes(pe)!=bytes(be): raise SystemExit('STOP entries differ')
        parts=parse_entries(pe,es); parts.sort(key=lambda x:x['first'])
        # no overlap + usable
        fu=u64(ph,40); lu=u64(ph,48)
        for i,p in enumerate(parts):
            if p['first']<fu or p['last']>lu or p['first']>p['last']: raise SystemExit('STOP geometry')
            if i and p['first']<=parts[i-1]['last']: raise SystemExit('STOP overlap')
        print('VERIFY PASS', {'parts':len(parts),'entries_crc':hex(crc(bytes(pe))),'first_usable':fu,'last_usable':lu,'my/alt':(u64(ph,24),u64(ph,32))})

def restore(image,backup_dir):
    if image.startswith('/dev'): raise SystemExit('STOP refuse device')
    # restore GPT sectors from saved full image-before (offline test)
    full=open(os.path.join(backup_dir,'full-image-before.bin'),'rb').read()
    # preserve current non-GPT? we restore full backup offline test
    open(image,'wb').write(full); print('RESTORED full image from offline backup')

if __name__=='__main__':
    a=sys.argv[1:]
    if not a: raise SystemExit('usage gpt-esp-create.py verify IMAGE | create IMAGE FIRST NUM NAME BACKUP_DIR [--dry-run] | restore IMAGE BACKUP_DIR')
    cmd=a[0]
    if cmd=='verify': verify(a[1])
    elif cmd=='create':
        dry='--dry-run' in a; pos=[x for x in a[1:] if x!='--dry-run']; create(pos[0],int(pos[1]),int(pos[2]),pos[3],ESP_GUID,pos[4],dry)
    elif cmd=='restore': restore(a[1],a[2])
    else: raise SystemExit('unknown')
