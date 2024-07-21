#pragma once

class FastNoise;

namespace Almond
{
    class Noise
    {
    public:
        Noise(int seed = 8);
        ~Noise();

        float GetFrequency() const;
        void SetFrequency(float frequency) const;

        int GetFractalOctaves() const;
        void SetFractalOctaves(int octaves) const;

        float GetFractalLacunarity() const;
        void SetFractalLacunarity(float lacunarity) const;

        float GetFractalGain() const;
        void SetFractalGain(float gain) const;

        float Get(float x, float y) const;

        // Static API
        static void SetSeed(int seed);
        static float PerlinNoise(float x, float y);
        static std::array<glm::vec4, 16> HBAOJitter();

    private:
        FastNoise* m_FastNoise = nullptr;
    };
}
