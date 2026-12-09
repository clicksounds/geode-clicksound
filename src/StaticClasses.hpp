#pragma once
#include <Geode/Geode.hpp>

struct downloadedzipStruc {
	bool StartedDownloading = false;
};

static constexpr int CS_MAX_SOUNDS = 12;
static constexpr float CS_MAX_PITCH_VARIATION_SEMITONES = 1.5f;
static downloadedzipStruc indexzip;
inline FMOD::ChannelGroup *CS_Group;
inline std::deque<FMOD::Channel*> CS_ActiveChannels;
inline float CS_GetPitchFactor(int64_t baseSemitones, int64_t pitchVariation) {
	float base = std::pow(2.f, static_cast<float>(baseSemitones) / 12.f);

	if (pitchVariation <= 0) return base;

	float rng = (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX)) * 2.f - 1.f;
	float variationSemitones = rng * (static_cast<float>(pitchVariation) / 10.f) * CS_MAX_PITCH_VARIATION_SEMITONES;
	return base * std::pow(2.f, variationSemitones / 12.f);
}
using namespace geode::prelude;

// Custom class for Caching sounds (Make it less laggy for mobile platforms and such)
class SoundCache {
  public:
	FMOD::Sound *m_sound = nullptr;
	std::string Volume;
	FMOD::Channel *soundChannel;

	SoundCache(std::string x) : Volume(x), soundChannel(nullptr) {
		if (!CS_Group) {
			FMODAudioEngine::sharedEngine()->m_system->createChannelGroup("CS_Group", &CS_Group);
		}
	}

	void Setsound(std::string soundFile) {
		if (m_sound) {
			m_sound->release();
			m_sound = nullptr;
		}
		if (soundFile.empty()) return;
		FMOD_MODE mode = FMOD_CREATESAMPLE | FMOD_LOOP_OFF | FMOD_2D;
		if (FMODAudioEngine::sharedEngine()->m_system->createSound(soundFile.c_str(), mode, nullptr, &m_sound) != FMOD_OK) {
			m_sound = nullptr;
		}
	}

	void PlayModded(bool TestButton = false) {
		if (!m_sound) {
			return;
		}
		Mod* mod = Mod::get();
		float getVolume = mod->getSettingValue<int64_t>(Volume);
		float getMasterVolume = mod->getSettingValue<int64_t>("master-volume");
		bool isSoundsEverywhere = mod->getSettingValue<bool>("sounds-everywhere");
		int64_t pitchVariation = std::clamp<int64_t>(mod->getSettingValue<int64_t>("pitch-variation"), 0, 10);
		int64_t baseSemitones = mod->getSettingValue<int64_t>("sfx-semitone");
		if (getVolume <= 0 && TestButton == true) {
			getVolume = 1;
		}
		if (TestButton == true && isSoundsEverywhere) return;
		getVolume = (getVolume * getMasterVolume) / 100;

		if (mod->getSettingValue<bool>("optimize-sounds")) {
			CS_ActiveChannels.erase(
				std::remove_if(CS_ActiveChannels.begin(), CS_ActiveChannels.end(), [](FMOD::Channel* ch) {
					bool playing = false;
					if (!ch || ch->isPlaying(&playing) != FMOD_OK) return true;
					return !playing;
				}),
				CS_ActiveChannels.end()
			);
			if (static_cast<int>(CS_ActiveChannels.size()) >= CS_MAX_SOUNDS) {
				FMOD::Channel* oldestChannel = CS_ActiveChannels.front();
				CS_ActiveChannels.pop_front();
				if (oldestChannel) oldestChannel->stop();
			}
		}

		FMOD::Channel* newChannel = nullptr;
		FMODAudioEngine::sharedEngine()->m_system->playSound(m_sound, CS_Group, true, &newChannel);
		soundChannel = newChannel;
		if (newChannel) {
			CS_ActiveChannels.push_back(newChannel);
			newChannel->setVolume(getVolume / 50.f);
			newChannel->setPitch(CS_GetPitchFactor(baseSemitones, pitchVariation));
			newChannel->setPaused(false);
		}
	}

	~SoundCache() {
		if (m_sound) {
			m_sound->release();
		}
	}
};

class MultiSoundCache {
  public:
	std::vector<SoundCache *> m_sounds;

	MultiSoundCache() {
		std::srand(static_cast<unsigned>(std::time(nullptr)));
	}

	void SetSounds(const std::vector<std::string> &soundFiles, const std::string &volume) {
		std::vector<SoundCache *> memsafe = m_sounds;
		m_sounds.clear();
		for (auto &sound : memsafe) {
			delete sound;
		}
		memsafe.clear();
		for (const auto &soundFile : soundFiles) {
			SoundCache *sound = new SoundCache(volume);
			sound->Setsound(soundFile);
			m_sounds.push_back(sound);
		}
	}

	void PlayRandom() {
		if (!m_sounds.empty()) {
			int randomIndex = std::rand() % m_sounds.size();
			m_sounds[randomIndex]->PlayModded();
		}
	}

	~MultiSoundCache() {
		for (auto &sound : m_sounds) {
			delete sound;
		}
	}
};

inline MultiSoundCache *ClickSoundIndex = new MultiSoundCache();
inline MultiSoundCache *ReleaseSoundIndex = new MultiSoundCache();
