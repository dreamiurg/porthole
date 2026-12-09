#!/bin/bash
# usage: run.sh script.txt  -> runs, converts snaps to PNG in out dir
S=$1; OUT=/home/user/porthole/apps/porthole/docs/first-run-setup/playtest-grownup-2
cd /home/user/porthole/apps/porthole
rm -f build/host/*.bmp
./build/host/snap --fresh --script $S 2>&1 | tail -40
cp $S $OUT/traces/
python3 - <<'PY'
import glob,os
from PIL import Image
for p in glob.glob('/home/user/porthole/apps/porthole/build/host/*.bmp'):
    n=os.path.basename(p)[:-4]
    Image.open(p).save(f'/home/user/porthole/apps/porthole/docs/first-run-setup/playtest-grownup-2/{n}.png')
PY
