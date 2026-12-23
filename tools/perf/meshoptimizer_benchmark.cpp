#include <benchmark/benchmark.h>
#include <meshoptimizer.h>
#include <cstddef>
#include <cstdint>
#include <vector>

static void BM_MeshoptVertexCacheGrid(benchmark::State& state) {
    constexpr unsigned int side = 160;
    constexpr unsigned int vertexCount = (side + 1) * (side + 1);
    std::vector<unsigned int> indices;
    indices.reserve(static_cast<std::size_t>(side) * side * 6);
    for (unsigned int z = 0; z < side; ++z) {
        for (unsigned int x = 0; x < side; ++x) {
            const unsigned int a = z * (side + 1) + x;
            const unsigned int b = a + 1;
            const unsigned int c = a + side + 1;
            const unsigned int e = c + 1;
            indices.insert(indices.end(), {a, c, b, b, c, e});
        }
    }
    std::vector<unsigned int> optimized(indices.size());
    for (auto _ : state) {
        meshopt_optimizeVertexCache(
            optimized.data(), indices.data(), indices.size(), vertexCount);
        benchmark::DoNotOptimize(optimized.data());
    }
    state.SetItemsProcessed(
        static_cast<int64_t>(state.iterations()) *
        static_cast<int64_t>(indices.size() / 3));
}
BENCHMARK(BM_MeshoptVertexCacheGrid);
