#ifndef DICT_API_H
#define DICT_API_H

#include "DictManager.h"

#include <map>
#include <string>

typedef std::map<std::string, std::string> DictParams;

// Handles all /api/dict/* HTTP routes for the Smart Dictionary module.
std::string handleDictRoute(DictManager& mgr, const std::string& method,
                            const std::string& path, const DictParams& p,
                            bool autosave, const std::string& backupPath,
                            int& status);

#endif // DICT_API_H
