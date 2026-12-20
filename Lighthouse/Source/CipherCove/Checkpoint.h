#pragma once

#include <filesystem>
#include <string>

namespace cove {
struct Game;

// Both desktop renderers use the same bounded, single-line checkpoint format.
constexpr size_t saveLength = 6 + 9 + 38;
enum class LoadResult { Missing, Loaded, Unavailable };
LoadResult loadCheckpoint(const std::filesystem::path& path, Game& game);
bool storeCheckpoint(const std::filesystem::path& path, const Game& game);
bool restrictLibrarySearch();
bool validSound(const unsigned char* data, size_t size);
}
