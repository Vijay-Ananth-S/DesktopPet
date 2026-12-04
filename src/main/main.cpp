// main.cpp
// --------
// Entry point. Kept tiny on purpose: everything is set up in Application.

#include "Application.h"

int main(int argc, char* argv[])
{
    desktoppet::Application app(argc, argv);
    return app.run();
}
