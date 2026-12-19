// Your project: an offscreen picture app. Edit freely; nothing here is graded.
// FRG Hub builds it with your framework (frg\src) and runs it offscreen: the picture it draws is in
// Output\RunProject\capture.png, and the Checks panel shows it. Picture.hpp and Picture.cpp are the app, and
// Shaders\picture.comp draws the picture; every .cpp in Source is built.
#include <Framework/Run.hpp>
#include "Picture.hpp"

int main(int argc, char** argv) { return FRG::Framework::Run<Apps::Picture>(argc, argv); }
