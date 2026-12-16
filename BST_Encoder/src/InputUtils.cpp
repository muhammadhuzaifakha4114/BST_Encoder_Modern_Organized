#include "InputUtils.h"

#include <iostream>
#include <stdexcept>

using std::cin;
using std::cout;
using std::string;

bool readCharacter(const string& prompt, char& result)
{
    string input;

    cout << prompt;
    std::getline(cin, input);

    if (input.length() != 1 || input[0] < 32 || input[0] > 126)
    {
        cout << "Invalid input! Enter exactly one printable character.\n";
        return false;
    }

    result = input[0];
    return true;
}

int readChoice()
{
    string input;

    cout << "\nEnter your choice: ";
    std::getline(cin, input);

    try
    {
        size_t position;
        int choice = std::stoi(input, &position);

        if (position != input.length())
            return -1;

        return choice;
    }
    catch (const std::invalid_argument&)
    {
        return -1;
    }
    catch (const std::out_of_range&)
    {
        return -1;
    }
}
