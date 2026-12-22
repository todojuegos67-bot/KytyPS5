// (menu-22) ds-settings.cpp fuera de Windows, para extremo.cpp.
#include <cstdlib>
inline int _putenv_s(const char* k, const char* v) { return *v ? setenv(k, v, 1) : unsetenv(k); }
