// Your project: an empty window app. Edit freely; nothing here is graded.
// FRG Hub builds it with your framework (frg\src) and runs it: offscreen, or in a window with "In a window" ticked.
// The run's log, summary and picture are in Output\RunProject. Window.hpp and Window.cpp are the app; add files beside
// them as it grows (every .cpp in Source is built). Shaders go in Source too: App::ShaderPath("Shaders/x.frag").
#include <Framework/Run.hpp>
#include "Window.hpp"

int main(int argc, char** argv) { return FRG::Framework::Run<Apps::Window>(argc, argv); }
