#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# After the comment change in answer/a's meadow.comp and the new why texts of Apps/116b/expected.spec:
# the app simulation again, both finished apps as RunApps runs them, and the one variant that patches the shader.
source /opt/vulkan14/env.sh
S=SCRATCH; R=${MAINTAINERS}/lessons/116/renders
cd $R
rm -rf $S/sim.new
flock SCRATCH python3 ${MAINTAINERS}/lessonkit/appsim.py /home/you/gpud-course 116 ../answer $S/sim.new > $S/sim.log 2>&1
echo "appsim exit $?"
for app in a b; do
    d=$S/ref$app; rm -rf $d; mkdir -p $d
    python3 /home/you/frgtools/unmark.py ../answer/$app $d > /dev/null
    cp /home/you/gpud-course/Apps/116$app/expected.spec $d/
    echo "==== reference-$app"
    flock SCRATCH bash /home/you/frgtools/refapp.sh $d 2>&1 | sed "s|$d/||g" | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    cmp $d/Output/RunApps/capture.png $R/reference-$app.png && echo "capture identical to renders/reference-$app.png"
    grep -hs "INFO  *\(Meadow\|Asteroids\)  " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
done
bash appvariants.sh a13-query-not-walked 2>&1
