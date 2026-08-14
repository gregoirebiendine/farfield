#ifndef FARFIELD_CONSTANTS_H
#define FARFIELD_CONSTANTS_H

namespace Constants
{
    namespace Chunk
    {
        inline constexpr auto SIZE = 16;
        inline constexpr auto AREA = SIZE*SIZE;
        inline constexpr auto VOLUME = SIZE*SIZE*SIZE;
        inline constexpr auto PAD_SIZE = SIZE+2;
        inline constexpr auto PAD_VOLUME = PAD_SIZE*PAD_SIZE*PAD_SIZE;
    }

    namespace Generation
    {
        inline constexpr auto DIRT_LAYER_THICKNESS = 4;
        inline constexpr auto TREE_CELL = 8;
        inline constexpr auto TREE_MAX_R = 3;
        inline constexpr auto TREE_MAX_H = 11;
        inline constexpr auto SEA_LEVEL = 42;
    }
}

#endif
