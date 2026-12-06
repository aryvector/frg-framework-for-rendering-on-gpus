# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 119: a layout of yours destroyed with the pipeline, tried with a test the course does not have.
    python3 layout_reuse.py COURSE > layout_reuse.out
The draft test below (first run 8 November with layer 1.3.275, where the run crashed) is appended to a copy of
tests/Test119RtPipelineBuilder.cpp: it builds two pipelines in turn with one layout of its own, the second after the
first is gone. Run unchanged and with the mutation '13 build: your layout destroyed' (mutations.py), under the layer
found by default (1.4.357 here). Prints how each run ended, the tests that failed, and every line of stderr that names
an error, a VUID or a signal."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref
DRAFT = r'''
FRG_TEST("draft: a layout of yours stays yours",
         "Kept out of the course: a learner's Build that destroys a layout it was given.",
         "")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RtPipelinesOffered(), "no ray tracing pipelines");
    const NoAssertions guard;
    const FRG::Test::ValidationWatch watch;
    {
        RtFeatures f;
        auto kit = RtKit(f);
        const Device& dev = kit->gpu.device;
        const Stages st(dev);
        auto set = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                       .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR).Build(dev);
        REQUIRE(set);
        const VkDescriptorSetLayout sh = set->Handle();
        VkPipelineLayoutCreateInfo li{};
        li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        li.setLayoutCount = 1u;
        li.pSetLayouts = &sh;
        VkPipelineLayout mine = VK_NULL_HANDLE;
        REQUIRE(vkCreatePipelineLayout(dev.Handle(), &li, nullptr, &mine) == VK_SUCCESS);
        for (int k = 0; k < 2; ++k)          // the second pipeline uses the layout after the first is gone
        {
            RtPipelineBuilder rb;
            rb.AddGeneralGroup(rb.AddShader(st.gen->Handle(), ShaderStage::RayGeneration));
            rb.AddGeneralGroup(rb.AddShader(st.miss->Handle(), ShaderStage::Miss));
            rb.AddTriangleHitGroup(rb.AddShader(st.hit->Handle(), ShaderStage::ClosestHit));
            rb.SetLayout(mine);
            auto pipeline = rb.Build(dev);
            REQUIRE_MESSAGE(pipeline, "Build " << k << " failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        }
        vkDestroyPipelineLayout(dev.Handle(), mine, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

'''
C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
A = '(layout, Pipeline::LayoutDeleter{VK_NULL_HANDLE});\n    else\n'
B = '(layout, Pipeline::LayoutDeleter{device.Handle()});\n    else\n'
assert REF.count(A) == 1
W = Path(tempfile.mkdtemp()); V = C / 'frg'
t = (V / 'tests' / 'Test119RtPipelineBuilder.cpp').read_text(); k = t.rindex('} // TEST_SUITE')
(W / 'Draft.cpp').write_text(t[:k] + DRAFT + t[k:])
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
TESTS = []
for t, src in (('TestMain', 'tests/TestMain.cpp'), ('TestCraft', 'tests/TestCraft.cpp'), ('Draft', str(W / 'Draft.cpp'))):
    subprocess.run(['g++', *FLAGS, '-c', src, '-o', str(W / f'{t}.o')], cwd=V, check=True)
    TESTS.append(str(W / f'{t}.o'))
for name, src in (('unchanged', REF), ('13 build: your layout destroyed', REF.replace(A, B))):
    objs = fastref.objects(src, FLAGS, cwd=V)
    subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), '-lshaderc', '-pthread', '-lvulkan'], cwd=V, check=True)
    r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env={**os.environ, 'FRG_NO_RECORD': '1'}, timeout=900)
    print(f'== {name}: exit code {r.returncode}')
    out = r.stdout.splitlines()
    for l in out:
        if l.strip().startswith(('FAILED', 'CRASHED')) or 'draft' in l or 'SIG' in l: print('  ' + l.rstrip())
    for l in out[-4:]: print('  ' + l.rstrip())
    print('  stderr lines naming an error, a VUID or a signal:')
    for l in r.stderr.splitlines():
        if any(w in l for w in ('ERROR', 'Error', 'VUID', 'SIG', 'signal', '<-')): print('    ' + l.rstrip()[:400])
shutil.rmtree(W)
