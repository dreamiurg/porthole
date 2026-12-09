#!/bin/bash
# usage: run.sh script.txt  -> runs snap, converts snaps to png in ./out
S=$(dirname "$0")
cd /home/user/porthole/apps/porthole
rm -f build/host/*.bmp
./build/host/snap --fresh --script "$S/$1" 2>&1 | grep -v '^$' | tail -40
mkdir -p $S/out
python3 -c "
import glob,os
from PIL import Image
for p in glob.glob('build/host/*.bmp'):
    Image.open(p).save('$S/out/'+os.path.basename(p)[:-4]+'.png')
"
