// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (voz1) "Demon's Souls" PC port: voice chat between the players of the same game session (co-op / duel).
// The game has no voice chat of its own (the eboot imports no libSceVoice / libSceVoiceQoS / libSceAudioIn: on PS5
// that was the system's party chat), so this is the port's own: the default microphone and speakers (WASAPI), IMA ADPCM
// 16 kHz mono (64 kbps), through the server's UDP relay (3758) to the players that share a game session with me only.
// Everything runs on two threads of its own at below-normal priority: nothing on the render thread or the game's.
#include <cstdint>
#include <string>
#include <vector>

namespace Port::Voz {

// (voz2) The voice chat is on or off (the launcher); while on, the others are always heard and my microphone is open
// mic (the noise gate) unless I silenced it (F3 / V / the pad's mic button): silenced = the capture device is closed.
enum Mode : int { kOff = 0, kOn = 1 };

// Once: the network and audio threads. host(): the server (called on the net thread: it may block); token(): the
// relay token of the logged account (libs/network.cpp).
void Start(std::string (*host)(), std::string (*token)());
// Called when the indicator appears / goes (from the audio thread): the overlay redraws (ds-menu.cpp Bump).
void SetBump(void (*bump)());

void SetMode(int mode); // kOff closes the microphone and the speakers and tells the server at once (any other: kOn)
int  GetMode();
void SetVolume(int percent); // 0-300 (voz-vol: was 0-200)
int  GetVolume();             // (voz-vol) the voices' volume now, %
void SetMuted(const std::string& csv_names);
bool ToggleMuted(const std::string& name); // true: muted now
bool IsMuted(const std::string& name);
std::string MutedCsv();
// (voz2) My microphone: false = silenced (the default; nothing is captured, the device is closed), true = open mic.
void SetMicOn(bool on);
bool MicOn();

// Someone is speaking (or I am): one relaxed atomic load, read by the overlay each frame.
bool IndicatorWanted();
bool Active(); // the voice is on and someone of my session has it on too (one atomic load)
struct Talker {
	std::string name;
	bool        me    = false;
	float       level = 0.0f; // 0..1
};
std::vector<Talker> Talkers();          // who speaks now (under a mutex; only while IndicatorWanted())
std::vector<std::string> Peers();       // the players of my session with the voice on (my voice goes to them)
bool ServerHasVoice();                  // false: no answer to the voice hello (an old server)
bool MicOpen();                         // the capture device is open now

} // namespace Port::Voz
