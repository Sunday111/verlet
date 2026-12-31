#include "klvk/error_handling.hpp"
#include "verlet/verlet_app.hpp"

void Main(int argc, char** argv)
{
    verlet::VerletApp app;
    app.RunWithArguments(argc, argv);
}

int main(int argc, char** argv)
{
    return klvk::ErrorHandling::InvokeAndCatchAll([&] { Main(argc, argv); });
}
