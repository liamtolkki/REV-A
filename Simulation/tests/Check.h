#pragma once

#include <cstdlib>
#include <iostream>

// Keep both the command and its check active in Release builds.
#define CHECK(...) \
    do { \
        if (!(__VA_ARGS__)) { \
            std::cerr << __FILE__ << ':' << __LINE__ << " failed: " << #__VA_ARGS__ << '\n'; \
            std::exit(EXIT_FAILURE); \
        } \
    } while (false)
