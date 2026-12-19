"""Lesson 70: why the second signal at COMPUTE_SHADER passes on the course's GPU. Needs the maintainer's files: the
reference app (reference/reference_apps/lesson70) and a scratch course with the reference engine, as variants.py does.
    python3 signal70.py SCRATCH_COURSE > signal.out

The reference app with the second signal at COMPUTE_SHADER (Step 5's last row), and one more command at the end of the
second submission: a fill of a 48 MiB buffer at the CLEAR stage, which a signal at COMPUTE_SHADER does not wait for.
When WaitFor(2) returns, the app reads the fill's last word at once and logs it, with the counter's value. If the
signal came before the fill was done, some run would log a word that is not the fill's. Five runs through RunApps."""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson70')
APP = W / 'apps' / 'lesson70'
CHANGES = [
    ('AddSignal(timeline.Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 2)', 'AddSignal(timeline.Handle(), written, 2)'),
    ('    auto readback = Take(',
     '    auto big = Take(FRG::Resources::BufferBuilder().SetSize(48u << 20).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)'
     '.SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).Build(device, allocator), "Creating the big buffer");\n'
     '    static_cast<uint32_t*>(big.MappedData())[(12u << 20) - 1] = 0u;\n'
     '    auto readback = Take('),
    ('    FRG::Resources::RecordHostReadBarrier(secondHalf.Handle(), VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);',
     '    FRG::Resources::RecordHostReadBarrier(secondHalf.Handle(), VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);\n'
     '    vkCmdFillBuffer(secondHalf.Handle(), big.Handle(), 0, VK_WHOLE_SIZE, 0xABCDABCDu);\n'
     '    FRG::Resources::RecordHostReadBarrier(secondHalf.Handle(), VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);'),
    ('    if (!timeline.WaitFor(2)) Fail("Waiting for the second submission failed");',
     '    if (!timeline.WaitFor(2)) Fail("Waiting for the second submission failed");\n'
     '    {   const uint32_t last = static_cast<const volatile uint32_t*>(big.MappedData())[(12u << 20) - 1];\n'
     '        const uint64_t value = timeline.Value() ? *timeline.Value() : 0u;\n'
     '        FRG::Core::LogInfo() << LogCategory() << "WaitFor(2) returned: counter " << value << ", the fill\'s last word "\n'
     '                       << (last == 0xABCDABCDu ? "written" : "NOT written yet") << FRG::Core::End(); }'),
]
if APP.exists(): shutil.rmtree(APP)
APP.mkdir()
for g in ('README.md', 'expected.spec'):
    shutil.copy(W / '..' / 'keep70' / g, APP / g)
t = (REF / 'main.cpp').read_text()
for a, b in CHANGES:
    assert t.count(a) == 1, a
    t = t.replace(a, b)
(APP / 'main.cpp').write_text(t)
shutil.copy(REF / 'shader.comp', APP / 'shader.comp')
for run in range(1, 6):
    r = subprocess.run(['./RunApps.sh', '70'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    result = [l.strip() for l in r.stdout.splitlines() if 'passing' in l or 'stopped' in l or 'exited' in l]
    log = (APP / 'build' / 'run.log').read_text()
    said = [l.split('Lesson70', 1)[1].strip() for l in log.splitlines() if 'WaitFor(2) returned' in l]
    hazards = sum(1 for l in log.splitlines() if 'SYNC-HAZARD' in l or 'Validation Error' in l)
    print(f'run {run}: RunApps {"; ".join(result) or r.stdout.strip().splitlines()[-1]}; layer messages {hazards}; '
          f'{said[0].rsplit("main.cpp", 1)[0].strip() if said else "no line logged"}')
