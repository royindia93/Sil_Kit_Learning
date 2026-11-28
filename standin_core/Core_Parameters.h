// STAND-IN for FE_SiL_Core's Core_Parameters.h (not seen in source; fields taken from the notes).
#pragma once
#include <cstdint>
#include <string>

struct sPathParameter    { std::string path; bool isFolder = false; bool shouldExist = false; bool isOptional = true; };
struct sIntegerParameter { int64_t value = 0; int64_t minimum = 0; int64_t maximum = 0; };
struct sDoubleParameter  { double value = 0.0; double minimum = 0.0; double maximum = 0.0; };
