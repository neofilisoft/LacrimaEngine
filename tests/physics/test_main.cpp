#include "core/TestFramework.h"

namespace lacrima::test
{
    bool TestRegistry::s_currentTestFailed = false;
}

int main()
{
    return lacrima::test::TestRegistry::Get().RunAll();
}

