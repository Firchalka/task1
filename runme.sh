#!/bin/bash

RESULT=result.txt
rm -f "$RESULT"
: > "$RESULT"

log() {
    printf '%s\n' "$1" >> "$RESULT"
}

stat_line() {
    local f="$1"
    local blocks
    blocks=$(stat -c %b "$f")
    printf '%s logical=%s bytes blocks=%s allocated=%s bytes\n' \
        "$f" \
        "$(stat -c %s "$f")" \
        "$blocks" \
        "$((blocks * 512))"
}

log "===== TEST REPORT ====="

log "Build expected: successful compilation with make"
make clean >> "$RESULT" 2>&1
if ! make >> "$RESULT" 2>&1; then
    log "Build actual: FAILED"
    cat "$RESULT"
    exit 1
fi
log "Build actual: OK"
log ""

log "Test 1: create fileA"
log "Expected: fileA size 4194305 bytes, with 0x01 at offsets 0, 10000, 4194304"
bash ./create_test_file.sh >> "$RESULT" 2>&1
stat_line fileA >> "$RESULT"
log ""

log "Test 2: copy fileA to fileB with default block size"
log "Expected: fileB logically equal to fileA and significantly fewer allocated blocks"
./myprogram fileA fileB
stat_line fileB >> "$RESULT"
log ""

log "Test 3: compress fileA and fileB with gzip"
log "Expected: fileA.gz and fileB.gz have almost the same size because logical contents are identical"
gzip -kf fileA
gzip -kf fileB
stat -c '%n size=%s bytes' fileA.gz >> "$RESULT"
stat -c '%n size=%s bytes' fileB.gz >> "$RESULT"
log ""

log "Test 4: decompress fileB.gz to stdout and save to fileC through myprogram"
log "Expected: fileC logically equal to fileA and sparse"
gzip -cd fileB.gz | ./myprogram fileC
stat_line fileC >> "$RESULT"
log ""

log "Test 5: copy fileA to fileD with block size 100"
log "Expected: fileD logically equal to fileA and remains sparse"
./myprogram -b 100 fileA fileD
stat_line fileD >> "$RESULT"
log ""

log "Test 6: stat of all files"
log "Expected: fileB and fileC much smaller in allocated size than fileA; fileA.gz and fileB.gz close"
for f in fileA fileA.gz fileB fileB.gz fileC fileD; do
    stat_line "$f" >> "$RESULT"
done

log ""
log "===== ALL TESTS DONE ====="

cat "$RESULT"
