// The robot child of Child.cpp, but with nothing under him except the rides of round six (61 and on): eight hours, by the same limits.
#define main child_main
#include "Child.cpp"
#undef main

static void Say(const char* name,const char* value)
{
#ifdef _WIN32
    if(!std::getenv(name)) _putenv_s(name,value);
#else
    setenv(name,value,0);
#endif
}

int main()
{
    Say("CHILD_FIRST","61"); Say("CHILD_HOURS","8"); Say("CHILD_JOBS","4");
    return child_main();
}
