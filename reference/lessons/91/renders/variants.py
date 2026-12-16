# Lesson 91: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 91. Each wrong version is one change to the answer's Meshlets.cpp (the same changes as
# mutations.py's, which makes them to refimpl.cpp and runs the tests).
A = 'answer:src/MeshShading/Meshlets.cpp'
FITS = '        if (current.vertexCount + fresh > maxVertices || current.triangleCount + 1u > maxTriangles)'
CUTOFF = '    cone.cutoff = smallest > 0.0f ? std::sqrt(1.0f - smallest * smallest) : 1.0f;'
CULLED = ('    return cone.axis[0] * viewDir[0] + cone.axis[1] * viewDir[1] + cone.axis[2] * viewDir[2] > cone.cutoff;'
          '   // edge-on kept')

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7
    ('repeat_twice', A, '            for (int j = 0; j < k; ++j) held = held || indices[t + j] == indices[t + k];\n', ''),
    ('not_looked_up', A, '            if (found != local.end())\n                index = found->second;',
     '            if (false)\n                index = found->second;'),
    ('vertex_limit_ignored', A, FITS, '        if (current.triangleCount + 1u > maxTriangles)'),
    ('map_kept', A, '            local.clear();                       // the map belongs to one meshlet\n', ''),
    ('offset_bytes', A,
     '            current = Meshlet{uint32_t(build.vertices.size()), 0u, uint32_t(build.triangles.size() / 3u), 0u};',
     '            current = Meshlet{uint32_t(build.vertices.size()), 0u, uint32_t(build.triangles.size()), 0u};'),
    ('under_3', A, '    if (maxVertices < 3u || maxVertices > 256u || maxTriangles == 0u) return build;',
     '    if (maxVertices == 0u || maxVertices > 256u || maxTriangles == 0u) return build;'),
    # Step 8
    ('no_entry', A, '                    back.push_back(~0u);\n', ''),
    ('tri_in_build', A, '", triangle " + std::to_string(t) + ": local index "',
     '", triangle " + std::to_string(m.triangleOffset + t) + ": local index "'),
    # Step 9
    ('sine_past_90', A, CUTOFF, '    cone.cutoff = std::sqrt(std::max(0.0f, 1.0f - smallest * smallest));'),
    ('not_normalised', A, '    cone.axis = {sum[0] / length, sum[1] / length, sum[2] / length};',
     '    cone.axis = {sum[0], sum[1], sum[2]};'),
    ('last_dot', A,
     '        smallest = std::min(smallest, cone.axis[0] * n[0] + cone.axis[1] * n[1] + cone.axis[2] * n[2]);',
     '        smallest = std::max(-1.0f, cone.axis[0] * n[0] + cone.axis[1] * n[1] + cone.axis[2] * n[2]);'),
    ('no_axis_guard', A, '    if (normals.empty() || length < 1e-6f) return cone;', '    if (normals.empty()) return cone;'),
    ('or_equal', A, CULLED,
     '    return cone.axis[0] * viewDir[0] + cone.axis[1] * viewDir[1] + cone.axis[2] * viewDir[2] >= cone.cutoff;'),
    ('smallest_from_max', A,
     '    float smallest = 1.0f;   // the cosine of the half-angle; from 1, never past it, so the root below is of 0 or more',
     '    float smallest = 3.4e38f;'),
]

COMPILES = [
    # Step 6: ConeCulled's definition without the header's noexcept
    ('noexcept_dropped', 'bool Culled(float dot) noexcept;\n'
     'bool Culled(float dot) { return dot > 0.0f; }\n'
     'int main() { return int(Culled(1.0f)); }\n', 'error',
     "error C2382: 'Culled': redefinition; different exception specifications"),
]
