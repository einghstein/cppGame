#include "Speaker.h"

namespace
{
constexpr unsigned Rate = 44100;        // samples per second
constexpr std::size_t MostAtOnce = 32;
constexpr float FullVolumeWithin = 3;   // metres; farther away it gets quieter
constexpr float PitchVariety = 0.08f;   // so that the same sound never gets boring

std::vector<std::int16_t> samplesOf(const Tone& tone)
{
    std::minstd_rand random;
    std::uniform_real_distribution<float> anything(-1, 1);
    const std::size_t length = std::size_t(tone.seconds * Rate); // of one repetition
    std::vector<std::int16_t> samples(length * std::size_t(tone.times));
    float turn = 0, rustle = 0;
    for (std::size_t i = 0; i < samples.size(); ++i)
    {
        const float progress = float(i % length) / float(length);
        const float step = 2 * Pi * mix(tone.from, tone.to, progress) / Rate;
        turn = std::remainder(turn + step, 2 * Pi);
        const float note = 0.8f * std::sin(turn) + 0.2f * std::sin(2 * turn);

        // Noise without the pitches above the wanted one, brought back to the same loudness.
        const float sharpness = 1 - std::exp(-step);
        rustle += (anything(random) - rustle) * sharpness;
        const float noise = rustle * 0.9f / std::sqrt(sharpness / (2 - sharpness));

        const float fade = std::min(float(i % length) / (tone.swell * Rate), 1.f) * (1 - progress) * (1 - progress);
        samples[i] = std::int16_t(32767 * std::clamp(mix(note, noise, tone.noise) * fade * tone.volume, -1.f, 1.f));
    }
    return samples;
}
}

void Speaker::play(const Scene& scene)
{
    if (!on)
    {
        playing.clear();
        keepsOpen.reset();
        return;
    }
    for (std::size_t i = buffers.size(); i < scene.tones.size(); ++i)
    {
        const auto samples = samplesOf(scene.tones[i]);
        buffers.emplace_back(samples.data(), samples.size(), 1, Rate, std::vector{sf::SoundChannel::Mono});
    }

    if (!keepsOpen && !buffers.empty())
    {
        keepsOpen.emplace(buffers.front());
        on = sf::PlaybackDevice::getDevice().has_value(); // false if there is nothing to play sounds on
    }
    if (!on)
        return;

    sf::Listener::setGlobalVolume(100 * scene.volume);
    const Vec3 ears = scene.camera.position, ahead = directionFrom(scene.camera.yaw, scene.camera.pitch);
    sf::Listener::setPosition({ears.x, ears.y, ears.z});
    sf::Listener::setDirection({ahead.x, ahead.y, ahead.z});

    playing.remove_if([](const sf::Sound& sound) { return sound.getStatus() == sf::Sound::Status::Stopped; });
    for (const auto& [tone, position, volume] : scene.sounds)
    {
        if (playing.size() >= MostAtOnce)
            playing.pop_front();
        sf::Sound& sound = playing.emplace_back(buffers[std::size_t(tone)]);
        sound.setPosition({position.x, position.y, position.z});
        sound.setMinDistance(FullVolumeWithin);
        sound.setVolume(100 * std::min(volume, 1.f));
        sound.setPitch(std::uniform_real_distribution<float>(1 - PitchVariety, 1 + PitchVariety)(random));
        sound.play();
    }
}
