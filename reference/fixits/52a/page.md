kind: tests
title: Their anisotropy test never runs
whose: a colleague's tests

A colleague's `MyTests.cpp` holds two tests of Lesson 52's `PlanTexture`, both of anisotropic filtering, and neither
ever fails: one passes, and the other is skipped on every GPU. FixIt judges them as `JudgeTests.bat 52` judged
yours: on the correct `PlanTexture` and on two planted bugs, on this GPU and on one without `samplerAnisotropy`. It
builds on your Lesson 51, so FixIt runs it only once `TestEngine.bat 51` has passed. Fix `MyTests.cpp`; leave
`subject/` and `planted/` as they are.

@output
The first test is skipped on this GPU, which has `samplerAnisotropy`, and ran in no world at all; bug 01 goes through.

@hint1
Lesson 52, Step 2: which two questions are there about a feature? Which one does their skip ask, and of which device?

@hint2
`kit->gpu.device.EnabledFeatures()` says what this device was made with, and `MakeKit()` makes it without
`samplerAnisotropy`, so the answer is false on every GPU and the test always skips. Ask the GPU instead
(`vkGetPhysicalDeviceFeatures`), and when it has the feature, make the kit that turns it on, as Lesson 52, Step 11 does.

@answer
```
        VkPhysicalDeviceFeatures has{};   // what the GPU has: a device made without the feature still has a GPU with it
        vkGetPhysicalDeviceFeatures(FRG::Test::MakeKit()->gpu.device.PhysicalHandle(), &has);
        FRG_REQUIRE_GPU_SUPPORT(has.samplerAnisotropy, "this GPU has no samplerAnisotropy");
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetSamplerAnisotropy(true); });
```

in place of their first two lines in the block. The test then runs on this GPU and catches bug 01, a `PlanTexture`
that does not clamp anisotropy to the device's limit; on the GPU without the feature it is still skipped, rightly.
