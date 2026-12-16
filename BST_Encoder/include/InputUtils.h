#ifndef INPUT_UTILS_H
#define INPUT_UTILS_H

#include <string>

// Reads exactly one printable ASCII character. Returns false if invalid.
bool readCharacter(const std::string& prompt, char& result);

// Reads a menu choice. Returns -1 if the input is not a valid integer.
int readChoice();

#endif // INPUT_UTILS_H
