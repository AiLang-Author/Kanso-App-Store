// The voices of a DX7, and the banks of 32 of them that .syx files hold.

#pragma once

#include "Settings.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

static const int kNameLength = 10;
static const int kBankVoices = 32;
static const int kPackedVoice = 128;	// bytes
static const int kBankBytes = kBankVoices * kPackedVoice;

using Bytes = std::array<uint8_t, kVoiceBytes>;

struct Voice {
	Bytes		bytes = {};
	std::string	name;
};

struct Bank {
	std::string						name;
	std::array<uint8_t, kBankBytes>	packed = {};

	Voice Get(int number) const;
	// Operators that are off, the highest bit for operator 1, get an output level of 0.
	// A DX7 has nothing else for them.
	void Put(int number, const Voice& voice, unsigned off = 0);
};

Bytes InitVoice();

// The 33 banks that are in the plug-in.
const std::vector<Bank>& OwnBanks();

// Banks and single voices in a file. False with the reason when there are none.
bool ReadFile(const std::string& path, std::vector<Bank>& banks,
	std::vector<Voice>& voices, std::string& problem);
// Also for what is in the memory of a file.
bool ReadSysex(const uint8_t* data, size_t size, std::vector<Bank>& banks,
	std::vector<Voice>& voices, std::string& problem);
bool WriteBank(const std::string& path, const Bank& bank);
bool WriteVoice(const std::string& path, const Voice& voice);
