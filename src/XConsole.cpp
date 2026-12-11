#include "XConsole.h"
#ifdef _WIN32
    #include <conio.h>      // _getch()
#elif defined(__unix__) || defined(__unix) || defined(__gnu_linux__)
    #include <termios.h>    // tcgetattr(), tcsetattr()
    #include <unistd.h>     // STDIN_FILENO
#else
    #error "Platform other than Windows and Unix-like not supported yet"
#endif
#include <cstdio>           // getchar()
#include <cstring>          // strchr()
#include <filesystem>       // std::filesystem::exists()
#include <iostream>         // std::cerr
#include <string>           // std::string
#include <system_error>     // std::error_code

namespace {

//
//      In-Module Types
//
class C_RawStdin
/*! Keys are read neither line-buffered nor echoed during the lifetime.
*/
{
public:

    // Nonvirtuals
#ifdef _WIN32
    int getKey() const { return _getch(); }
#else
    C_RawStdin()
    {
        tcgetattr(STDIN_FILENO, &m_oldAttr);
        auto raw = m_oldAttr;
        raw.c_lflag &= ~tcflag_t(ICANON|ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    }
    ~C_RawStdin() { tcsetattr(STDIN_FILENO, TCSANOW, &m_oldAttr); }
    int getKey() const { return getchar(); }

private:

    // Data
    termios     m_oldAttr;
#endif
};

} // namespace

namespace bux {

//
//      Functions
//
void getKeyPunch(std::string_view msg, int &key, const char *keyFilter)
{
    std::cerr <<msg;
    const C_RawStdin raw_stdin;
    int c;
    do c = raw_stdin.getKey();
    while (keyFilter && !strchr(keyFilter, c));

    std::cerr <<char(c) <<'\n';
    key = c;
}

void pressAKey()
{
    C_RawStdin{}.getKey();
}

bool testWritability(const char *file)
{
    if (std::error_code ec; std::filesystem::exists(file, ec))
    {
        int c;
        getKeyPunch(std::string(file).append(" already exists. Overwrite it ?(y/n)"), c, "ynYN");
        if (c == 'n' || c == 'N')
            return false;
    }
    return true;
}

} // namespace bux
