#!/usr/bin/env bash
# Lesson 96: does this GPU's sampler filter anisotropically through textureGrad? App A's reference app, built twice
# against the reference framework (frgtools/refapp.sh --build-only), with the sampler's own anisotropy made an option
# (--sampler_anisotropy, the device asked for samplerAnisotropy) and one sample a pixel (--taps 1): once as it is, each
# sample with textureGrad and the stored rates; once with texture(), the rates the GPU takes itself in the second pass.
# Each is run with the sampler's anisotropy at 1 and at 16, and the two pictures counted against each other.
#   bash aniso.sh > aniso.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/aniso96
rm -rf "$WORK"; mkdir -p "$WORK"
source /opt/vulkan14/env.sh
for form in textureGrad texture; do
    d=$WORK/$form
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
    python3 - "$d/Source" "$form" <<'PY'
import sys
from pathlib import Path
src, form = Path(sys.argv[1]), sys.argv[2]
def edit(f, old, new):
    p = src / f; s = p.read_text(); assert s.count(old) == 1, (f, old); p.write_text(s.replace(old, new))
edit('Tiles.hpp', 'uint32_t taps_{16u};', 'uint32_t taps_{16u};\n    float    samplerAnisotropy_{1.f};')
edit('Tiles.cpp', '"the most samples the resolve takes along a pixel\'s long side (1: no anisotropic filtering)", taps_);',
     '"the most samples the resolve takes along a pixel\'s long side (1: no anisotropic filtering)", taps_);\n'
     '    AddOption("sampler_anisotropy", "the sampler\'s own anisotropy", samplerAnisotropy_);')
edit('Tiles.cpp', '    features.GraphicsOperations();\n',
     '    features.GraphicsOperations();\n    features.Require(&VkPhysicalDeviceFeatures::samplerAnisotropy);\n')
edit('Tiles.cpp', '                        .SetAddressMode(Resources::AddressMode::Repeat)\n',
     '                        .SetAddressMode(Resources::AddressMode::Repeat)\n                        .SetAnisotropy(samplerAnisotropy_)\n')
if form == 'texture':
    edit('Shaders/resolve.frag', 'sum += textureGrad(materials[nonuniformEXT(place)], at, step, shorter).rgb;',
         'sum += texture(materials[nonuniformEXT(place)], at).rgb;')
PY
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "$form: the build failed"; exit 1; }
    for a in 1 16; do
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/out$a" --output_image "$d/a$a.png" --taps 1 \
            --sampler_anisotropy $a > "$d/run$a.log" 2>&1
        rc=$?
        # The framework logs every message of the layer as a line of ERROR ("ERROR    Validation ...").
        echo "$form, --taps 1, the sampler's anisotropy $a: exit $rc, $(grep -c -E ' ERROR |hazard detected' "$d/run$a.log") lines of ERROR or of a hazard in the log"
        [[ $form == textureGrad && $a == 1 ]] && grep -E "Instance created" "$d/run$a.log" | sed 's/^[0-9:.]* *INFO *[A-Za-z]* *//; s/  [A-Za-z]*\.cpp:[0-9]*$//'
    done
    python3 -c "
import sys
from PIL import Image, ImageChops
a, b = (Image.open(p).convert('RGB') for p in sys.argv[1:3])
n = a.width * a.height - ImageChops.difference(a, b).convert('L').point(lambda v: 255 if v else 0).histogram()[0]
print(f'{sys.argv[3]}: the two pictures differ in {n} of {a.width * a.height} pixels')" "$d/a1.png" "$d/a16.png" "$form"
done
rm -rf "$WORK"/*/Build
