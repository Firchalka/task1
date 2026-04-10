#!/bin/bash

SIZE=$((4 * 1024 * 1024 + 1))

dd if=/dev/zero of=fileA bs=1 count=$SIZE 2>/dev/null

printf '\x01' | dd of=fileA bs=1 seek=0 count=1 conv=notrunc 2>/dev/null
printf '\x01' | dd of=fileA bs=1 seek=10000 count=1 conv=notrunc 2>/dev/null
printf '\x01' | dd of=fileA bs=1 seek=$((SIZE - 1)) count=1 conv=notrunc 2>/dev/null

echo "fileA created"
