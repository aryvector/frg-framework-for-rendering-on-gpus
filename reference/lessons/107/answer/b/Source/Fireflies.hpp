//@@ step 13
// Fireflies: a night meadow whose shader goes wrong at a few pixels, says so itself with debugPrintfEXT, and the app
// marks the pixels it was told of.
#pragma once

#include <Framework/App.hpp>
//@@ step 14
#include <Pipelines/Pipeline.hpp>
//@@ step 13
#include <Resources/Buffer.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Fireflies final : public FRG::Framework::App
{
public:
    Fireflies();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 15
    FRG::Core::Result<void> Cleanup() override;
//@@ step 13

    /// One firefly, as the shader's struct (std430): 32 bytes, the colour at byte 16.
    struct Firefly final
    {
        glm::vec2 position;   ///< in pixels; a pixel's centre is at its whole numbers plus a half
        float     power;
        float     phase;      ///< of its pulse, in radians
        glm::vec3 colour;
        float     unused;     ///< std430 rounds the struct up to a multiple of 16 bytes
    };
//@@ step 14 until 16
    /// What the fragment shader is pushed: 16 bytes.
    struct Push final
    {
        VkDeviceAddress fireflies;   ///< the fireflies' address
        uint32_t        count;
        float           time;        ///< the frame's index
    };
//@@ step 16
    /// What the fragment shader is pushed: 24 bytes.
    struct Push final
    {
        VkDeviceAddress fireflies;   ///< the fireflies' address
        uint32_t        count;
        float           time;        ///< the frame's index
        uint32_t        guard;       ///< 1: the squared distance kept away from 0
    };
//@@ step 15
    /// One line the shader printed.
    struct Report final
    {
        int      x, y;      ///< the pixel
        uint32_t firefly;
        float    r2;        ///< the squared distance the shader divided by
        bool operator==(const Report&) const = default;
    };

    /// What the layer calls with each message; a line of the shader's is kept in the app the messenger was made for.
    static VKAPI_ATTR VkBool32 VKAPI_CALL Heard(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                                VkDebugUtilsMessageTypeFlagsEXT types,
                                                const VkDebugUtilsMessengerCallbackDataEXT* data, void* user);
//@@ step 13

private:
//@@ step 15
    FRG::Core::Result<void> MakeMessenger();
//@@ step 13
    FRG::Core::Result<void> MakeFireflies();
//@@ step 14
    FRG::Core::Result<void> MakeMeadow();
//@@ step 13

    uint32_t seed_{110u};
//@@ step 16
    bool     guard_{false};
//@@ step 13

//@@ step 15
    VkDebugUtilsMessengerEXT                messenger_{VK_NULL_HANDLE};
    std::vector<Report>                     heard_;    // since the frame began
    std::vector<Report>                     marked_;   // what the frame before said
//@@ step 13
    std::optional<FRG::Resources::Buffer>   fireflies_;
    VkDeviceAddress                         address_{0u};
//@@ step 14
    std::optional<FRG::Pipelines::Pipeline> meadow_;
//@@ step 13
};

} // namespace Apps
//@@ end
