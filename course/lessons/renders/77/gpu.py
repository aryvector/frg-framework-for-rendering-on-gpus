"""Lesson 77: what the two apps need of the GPU, as the course's GPU reports it (the Vulkan SDK's vulkaninfo).
    python gpu.py > gpu.out
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, the only Vulkan device."""
import re, subprocess

text = subprocess.run(['vulkaninfo'], capture_output=True, text=True, errors='replace').stdout.splitlines()


def first(name, after=0):
    """The first line that starts with name (then a space or a colon), and the `after` lines that follow it, joined."""
    for k, line in enumerate(text):
        if re.match(r'\s*' + name + r'[ :]', line):
            return re.sub(r'\s+=\s+', ' = ', ' '.join(l.strip() for l in text[k:k + 1 + after]))
    return name + ': not printed'


print(first('deviceName'))
print(first('apiVersion'))
print(first('textureCompressionBC'))
print(first('maxComputeSharedMemorySize'))
print(first('maxComputeWorkGroupCount', 3))
print(first('maxComputeWorkGroupInvocations'))
print(first('maxComputeWorkGroupSize', 3))
