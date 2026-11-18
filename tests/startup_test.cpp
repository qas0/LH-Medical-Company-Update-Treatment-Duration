#include "console.hpp"

#include <iostream>
#include <sstream>
#include <string>

int main()
{
    std::stringstream output;
    runConsole(output);

    std::string firstLine;
    std::getline(output, firstLine);
    if (firstLine != "LHM - Update treatment duration")
    {
        std::cerr << "FAIL: unexpected startup title. Received '" << firstLine << "'\n";
        return 1;
    }

    std::cout << "PASS: console displays the treatment duration title\n";
    return 0;
}
