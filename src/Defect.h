#pragma once

// A defect, either ground-truth (from WaferGenerator) or detected (from
// DefectDetector). Same shape either way: a position and a size. Shared
// between the two so main.cpp can compare one list against the other.
struct Defect {
    int x;         // center x, in pixels
    int y;         // center y, in pixels
    int radius;    // radius in pixels
};
