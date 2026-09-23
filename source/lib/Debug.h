#pragma once

// ============================================================
// Debug
// ------------------------------------------------------------
// LIBRARY PURPOSE: Debug output and assertions.
// ============================================================


#include <string>

namespace Debug
{
    // Writes an informational message.
    // TODO: Implement this function.
    void info(const std::string& Message) {}
    // Writes a warning message.
    // TODO: Implement this function.
    void warning(const std::string& Message) {}
    // Writes an error message.
    // TODO: Implement this function.
    void error(const std::string& Message) {}
    // Checks a condition and reports failures.
    // TODO: Implement this function.
    void assertCondition(bool Condition, const std::string& Message) {}
}
