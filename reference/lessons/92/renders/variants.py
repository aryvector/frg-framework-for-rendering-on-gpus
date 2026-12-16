# Lesson 92: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 92. Each wrong version is one change to the answer's MeshletStats.cpp.
A = 'answer:src/MeshShading/MeshletStats.cpp'
LANES = '            lanes += (uint64_t(m.vertexCount) + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;   // 64 bits'
DUP = '    if (stats.uniqueVertices > 0u) stats.duplication = float(stats.emittedVertices) / float(stats.uniqueVertices);'
FILL = '    if (maxTriangles > 0u) stats.triangleFill = float(stats.triangles) / (float(stats.meshlets) * float(maxTriangles));'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8
    ('unique_size', A, '    stats.uniqueVertices = uint32_t(std::set<uint32_t>(build.vertices.begin(), build.vertices.end()).size());',
     '    stats.uniqueVertices = uint32_t(build.vertices.size());'),
    ('empty_not_returned', A, '    if (stats.meshlets == 0u) return stats;   // an empty build: every field 0\n', ''),
    ('lanes_down', A, LANES, '            lanes += uint64_t(m.vertexCount / threadsPerGroup) * threadsPerGroup;'),
    ('lanes_32', A, LANES, '            lanes += uint64_t((m.vertexCount + threadsPerGroup - 1u) / threadsPerGroup) * threadsPerGroup;'),
    ('lanes_whole_build', A,
     '        if (threadsPerGroup > 0u)   // ceil(n / t) passes, every one of them t lanes\n' + LANES + '\n    }',
     '        lanes += m.vertexCount;\n    }\n'
     '    if (threadsPerGroup > 0u) lanes = (lanes + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;'),
    # Step 9
    ('whole_numbers', A, DUP,
     '    if (stats.uniqueVertices > 0u) stats.duplication = float(stats.emittedVertices / stats.uniqueVertices);'),
    ('dup_inverted', A, DUP,
     '    if (stats.emittedVertices > 0u) stats.duplication = float(stats.uniqueVertices) / float(stats.emittedVertices);'),
    ('dup_guard_meshlets', A, DUP,
     '    if (stats.meshlets > 0u) stats.duplication = float(stats.emittedVertices) / float(stats.uniqueVertices);'),
    ('fill_unguarded', A, FILL,
     '    stats.triangleFill = float(stats.triangles) / (float(stats.meshlets) * float(maxTriangles));'),
    ('fill_one_meshlet', A, FILL,
     '    if (maxTriangles > 0u) stats.triangleFill = float(stats.triangles) / float(maxTriangles);'),
]

COMPILES = []
