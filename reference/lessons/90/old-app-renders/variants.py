"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson90) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 90: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    Every file of the app, the mesh and fragment shaders among them, comes from the reference app (job D, 11 November: the
    learner writes them, so the course no longer ships them); README.md and expected.spec from the course. A variant's
    fourth item, if any, is environment variables for its runs (LP_NATIVE_VECTOR_WIDTH=128: llvmpipe's subgroups of 4). Every run has MESA_SHADER_CACHE_DISABLE=true: Mesa's shader cache ignores the vector
    width, so a cached shader of the other width would come back (measured 11 November).
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson90')
APP = W / 'apps' / 'lesson90'
B1 = '    barrier();   // the count is 0 before anyone adds to it\n'
SET0 = 'if (i == 0u) survivors = 0u;'
B2 = '    barrier();   // every survivor counted and written before the count is read\n'
V = [
    ('the reference app, unchanged', [], 1),
    ('the mesh shader takes its slot as its meshlet', [('shader.mesh', 'const uint id = payload.meshlets[gl_WorkGroupID.x];', 'const uint id = gl_WorkGroupID.x;')], 1),
    ('the task shader launches 16, not the count', [('shader.task', 'EmitMeshTasksEXT(survivors, 1u, 1u);', 'EmitMeshTasksEXT(16u, 1u, 1u);')], 1),
    ('no barrier before the launch', [('shader.task', B2, '')], 5),
    ('no barrier after the count is set to 0', [('shader.task', B1, '')], 5),
    ('no barrier at all', [('shader.task', B1, ''), ('shader.task', B2, '')], 1),
    # Added 11 November (job D).
    ('maintenance4 never enabled', [('main.cpp', 'v13.maintenance4 = maintenance4 ? VK_TRUE : VK_FALSE;', 'v13.maintenance4 = VK_FALSE;')], 1),
    ('taskShader not enabled', [('main.cpp', 'features.meshShader = features.taskShader = VK_TRUE;', 'features.meshShader = VK_TRUE;')], 1),
    ('the count set to 0 by invocation 15, with the barrier after it', [('shader.task', SET0, SET0.replace('0u', '15u', 1))], 1),
    ('the count set to 0 by invocation 15, no barrier after it', [('shader.task', SET0, SET0.replace('0u', '15u', 1)),
                                                                  ('shader.task', B1, '')], 5),
    ('the mesh shader\'s grid with x and y swapped', [('shader.mesh', 'vec2(float(id % 4u), float(id / 4u))',
                                                       'vec2(float(id / 4u), float(id % 4u))')], 1),
    ('nothing culled: every meshlet kept', [('shader.task', 'if (distance(c, nearest) <= 0.2) payload', 'if (true) payload')], 1),
    ('probe: the task shader launches gl_SubgroupSize workgroups, meshlets 0 on, default vectors', [('shader.task', '#extension GL_EXT_mesh_shader : require\n', '#extension GL_EXT_mesh_shader : require\n#extension GL_KHR_shader_subgroup_basic : require\n'),
              ('shader.task', 'if (distance(c, nearest) <= 0.2) payload.meshlets[atomicAdd(survivors, 1u)] = i;', 'payload.meshlets[i] = i;'),
              ('shader.task', 'EmitMeshTasksEXT(survivors, 1u, 1u);', 'EmitMeshTasksEXT(gl_SubgroupSize, 1u, 1u);')], 1),
    ('probe: the task shader launches gl_SubgroupSize workgroups, meshlets 0 on, subgroups of 4', [('shader.task', '#extension GL_EXT_mesh_shader : require\n', '#extension GL_EXT_mesh_shader : require\n#extension GL_KHR_shader_subgroup_basic : require\n'),
              ('shader.task', 'if (distance(c, nearest) <= 0.2) payload.meshlets[atomicAdd(survivors, 1u)] = i;', 'payload.meshlets[i] = i;'),
              ('shader.task', 'EmitMeshTasksEXT(survivors, 1u, 1u);', 'EmitMeshTasksEXT(gl_SubgroupSize, 1u, 1u);')], 1, {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}),
    ('the reference app, subgroups of 4', [], 1, {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}),
    ('no barrier before the launch, subgroups of 4', [('shader.task', B2, '')], 5, {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}),
    ('no barrier after the count is set to 0, subgroups of 4', [('shader.task', B1, '')], 5, {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}),
    # Added in the fix round (11 November): the launch's size in blue, and what it catches.
    ('culling in the mesh shader: every meshlet launched', [
        ('shader.task', 'if (distance(c, nearest) <= 0.2) payload.meshlets[atomicAdd(survivors, 1u)] = i;', 'payload.meshlets[i] = i; atomicAdd(survivors, 1u);'),
        ('shader.mesh', '    SetMeshOutputsEXT(4u, 2u);\n', '''    const vec2 c = vec2(-0.75 + 0.5 * float(id % 4u), -0.75 + 0.5 * float(id / 4u));
    if (distance(c, clamp(c, vec2(-0.5), vec2(0.5))) > 0.2) { SetMeshOutputsEXT(0u, 0u); return; }   // culled here
    SetMeshOutputsEXT(4u, 2u);
''')], 1),
    ('the blue 1, not the launch', [('shader.frag', 'float(vLaunch) / 16.0', '1.0')], 1),
    ('the count set to 0 by invocation 15, no barrier after it, subgroups of 4', [('shader.task', SET0, SET0.replace('0u', '15u', 1)),
                                                                                 ('shader.task', B1, '')], 5, {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}),
]
V = [(v[0], v[1], v[2], v[3] if len(v) > 3 else {}) for v in V]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs, env in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson90' / g, APP / g)
    for g in ('main.cpp', 'shader.task', 'shader.mesh', 'shader.frag'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '90'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin', 'MESA_SHADER_CACHE_DISABLE': 'true', **env})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
