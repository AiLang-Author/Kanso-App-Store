#include "Voice.h"

#include "Banks.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>

static const size_t kBankSysex = kBankBytes + 8;
static const size_t kVoiceSysex = kVoiceBytes + kNameLength + 8;
// Much more than any bank. A file that is larger is something else.
static const long kLargestFile = 4 * 1024 * 1024;

// The place in the packed voice of an operator, and what of the byte is used.
struct Field {
	int	setting;
	int	byte;
	int	shift;
	int	mask;
};

static const Field kFields[] = {
	{ kRate1, 0, 0, 0x7f }, { kRate2, 1, 0, 0x7f }, { kRate3, 2, 0, 0x7f },
	{ kRate4, 3, 0, 0x7f }, { kLevel1, 4, 0, 0x7f }, { kLevel2, 5, 0, 0x7f },
	{ kLevel3, 6, 0, 0x7f }, { kLevel4, 7, 0, 0x7f }, { kBreakPoint, 8, 0, 0x7f },
	{ kLeftDepth, 9, 0, 0x7f }, { kRightDepth, 10, 0, 0x7f }, { kLeftCurve, 11, 0, 3 },
	{ kRightCurve, 11, 2, 3 }, { kRateScaling, 12, 0, 7 }, { kDetune, 12, 3, 15 },
	{ kAmpSens, 13, 0, 3 }, { kVelocity, 13, 2, 7 }, { kOutLevel, 14, 0, 0x7f },
	{ kFixed, 15, 0, 1 }, { kCoarse, 15, 1, 31 }, { kFine, 16, 0, 0x7f }
};
static const int kPackedOperator = 17;

static const Field kCommon[] = {
	{ kPitchRate1, 102, 0, 0x7f }, { kPitchRate2, 103, 0, 0x7f },
	{ kPitchRate3, 104, 0, 0x7f }, { kPitchRate4, 105, 0, 0x7f },
	{ kPitchLevel1, 106, 0, 0x7f }, { kPitchLevel2, 107, 0, 0x7f },
	{ kPitchLevel3, 108, 0, 0x7f }, { kPitchLevel4, 109, 0, 0x7f },
	{ kAlgorithm, 110, 0, 31 }, { kFeedback, 111, 0, 7 }, { kKeySync, 111, 3, 1 },
	{ kLfoSpeed, 112, 0, 0x7f }, { kLfoDelay, 113, 0, 0x7f },
	{ kLfoPitch, 114, 0, 0x7f }, { kLfoAmp, 115, 0, 0x7f }, { kLfoSync, 116, 0, 1 },
	{ kLfoWave, 116, 1, 7 }, { kPitchSens, 116, 4, 7 }, { kTranspose, 117, 0, 0x7f }
};
static const int kPackedName = 118;

// A file may have anything in it, and the engine looks these up in tables.
static uint8_t
Limited(int id, int value)
{
	return (uint8_t)std::clamp(value, 0, (int)About(id).most);
}

static std::string
NameFrom(const uint8_t* bytes)
{
	std::string name;
	for (int i = 0; i < kNameLength; i++) {
		int c = bytes[i] & 0x7f;
		// What a DX7 shows for these.
		if (c == 92)
			c = 'Y';
		else if (c == 126)
			c = '>';
		else if (c == 127)
			c = '<';
		name += c < 32 ? ' ' : (char)c;
	}
	name.erase(name.find_last_not_of(' ') + 1);
	return name;
}

static void
NameTo(const std::string& name, uint8_t* bytes)
{
	for (int i = 0; i < kNameLength; i++) {
		const char c = i < (int)name.size() ? name[i] : ' ';
		bytes[i] = c < 32 || c > 126 ? ' ' : (uint8_t)c;
	}
}

static uint8_t
Checksum(const uint8_t* data, size_t size)
{
	int sum = 0;
	for (size_t i = 0; i < size; i++)
		sum -= data[i];
	return sum & 0x7f;
}

Voice
Bank::Get(int number) const
{
	const uint8_t* from = &packed[number * kPackedVoice];
	Voice voice;
	for (int op = 0; op < kOperators; op++)
		for (const Field& field : kFields) {
			const int id = op * kPerOperator + field.setting;
			voice.bytes[id] = Limited(id, (from[op * kPackedOperator + field.byte]
				>> field.shift) & field.mask);
		}
	for (const Field& field : kCommon)
		voice.bytes[field.setting] = Limited(field.setting,
			(from[field.byte] >> field.shift) & field.mask);
	voice.name = NameFrom(from + kPackedName);
	return voice;
}

void
Bank::Put(int number, const Voice& voice, unsigned off)
{
	uint8_t* to = &packed[number * kPackedVoice];
	std::memset(to, 0, kPackedVoice);
	for (int op = 0; op < kOperators; op++)
		for (const Field& field : kFields) {
			int value = voice.bytes[op * kPerOperator + field.setting];
			if (field.setting == kOutLevel && (off >> op & 1) != 0)
				value = 0;
			to[op * kPackedOperator + field.byte] |= (value & field.mask) << field.shift;
		}
	for (const Field& field : kCommon)
		to[field.byte] |= (voice.bytes[field.setting] & field.mask) << field.shift;
	NameTo(voice.name, to + kPackedName);
}

// INIT VOICE of the DX7: a sine from operator 1.
Bytes
InitVoice()
{
	Bytes bytes = {};
	for (int op = 1; op <= kOperators; op++) {
		for (int i = 0; i < 4; i++)
			bytes[Of(op, kRate1 + i)] = 99;
		for (int i = 0; i < 3; i++)
			bytes[Of(op, kLevel1 + i)] = 99;
		bytes[Of(op, kCoarse)] = 1;
		bytes[Of(op, kDetune)] = 7;
	}
	bytes[Of(1, kOutLevel)] = 99;
	for (int i = 0; i < 4; i++) {
		bytes[kPitchRate1 + i] = 99;
		bytes[kPitchLevel1 + i] = 50;
	}
	bytes[kKeySync] = 1;
	bytes[kLfoSpeed] = 35;
	bytes[kLfoSync] = 1;
	bytes[kPitchSens] = 3;
	bytes[kTranspose] = 24;
	return bytes;
}

const std::vector<Bank>&
OwnBanks()
{
	static const std::vector<Bank> sBanks = [] {
		std::vector<Bank> banks(kOwnBankCount);
		for (int i = 0; i < kOwnBankCount; i++) {
			banks[i].name = kOwnBankNames[i];
			std::memcpy(banks[i].packed.data(), kOwnBanks[i], kBankBytes);
		}
		return banks;
	}();
	return sBanks;
}

bool
ReadSysex(const uint8_t* data, size_t size, std::vector<Bank>& banks,
	std::vector<Voice>& voices, std::string& problem)
{
	auto bank = [&](const uint8_t* from) {
		Bank read;
		std::memcpy(read.packed.data(), from, kBankBytes);
		for (uint8_t& byte : read.packed)
			byte &= 0x7f;
		banks.push_back(read);
	};
	for (size_t at = 0; at < size;) {
		if (data[at] != 0xf0) {
			at++;
			continue;
		}
		size_t end = at + 1;
		while (end < size && data[end] < 0x80)
			end++;
		const size_t length = end + 1 - at;
		const uint8_t* message = data + at;
		if (end < size && data[end] == 0xf7 && length > 6 && message[1] == 0x43
			&& (message[2] & 0x70) == 0) {
			// The checksum is wrong in many files that are good.
			if (message[3] == 9 && length == kBankSysex)
				bank(message + 6);
			else if (message[3] == 0 && length == kVoiceSysex) {
				Voice voice;
				for (int id = 0; id < kVoiceBytes; id++)
					voice.bytes[id] = Limited(id, message[6 + id]);
				voice.name = NameFrom(message + 6 + kVoiceBytes);
				voices.push_back(voice);
			}
		}
		at = std::max(end, at + 1);
	}
	// Some collections are the 32 voices with nothing around them.
	if (banks.empty() && voices.empty() && size == kBankBytes
		&& std::none_of(data, data + size, [](uint8_t byte) { return byte > 0x7f; }))
		bank(data);
	if (banks.empty() && voices.empty()) {
		problem = "There are no DX7 voices in this file.";
		return false;
	}
	return true;
}

static std::string
LeafOf(const std::string& path)
{
	std::string leaf = path.substr(path.find_last_of('/') + 1);
	const size_t dot = leaf.find_last_of('.');
	return dot == std::string::npos || dot == 0 ? leaf : leaf.substr(0, dot);
}

using File = std::unique_ptr<FILE, int (*)(FILE*)>;

bool
ReadFile(const std::string& path, std::vector<Bank>& banks, std::vector<Voice>& voices,
	std::string& problem)
{
	File file(fopen(path.c_str(), "rb"), fclose);
	if (!file) {
		problem = "The file cannot be opened.";
		return false;
	}
	std::vector<uint8_t> data;
	uint8_t part[8192];
	size_t got;
	while ((got = fread(part, 1, sizeof(part), file.get())) > 0) {
		data.insert(data.end(), part, part + got);
		if ((long)data.size() > kLargestFile) {
			problem = "This file is too large for DX7 voices.";
			return false;
		}
	}
	const size_t before = banks.size();
	if (!ReadSysex(data.data(), data.size(), banks, voices, problem))
		return false;
	const size_t count = banks.size() - before;
	for (size_t i = 0; i < count; i++)
		banks[before + i].name = LeafOf(path)
			+ (count > 1 ? " " + std::to_string(i + 1) : "");
	return true;
}

static bool
Write(const std::string& path, const std::vector<uint8_t>& data)
{
	// The old file stays when the disk is full.
	const std::string part = path + ".part";
	File file(fopen(part.c_str(), "wb"), fclose);
	if (!file)
		return false;
	bool good = fwrite(data.data(), 1, data.size(), file.get()) == data.size();
	good = fclose(file.release()) == 0 && good;
	if (good && rename(part.c_str(), path.c_str()) == 0)
		return true;
	remove(part.c_str());
	return false;
}

bool
WriteBank(const std::string& path, const Bank& bank)
{
	std::vector<uint8_t> data = { 0xf0, 0x43, 0, 9, 0x20, 0 };
	data.insert(data.end(), bank.packed.begin(), bank.packed.end());
	data.push_back(Checksum(bank.packed.data(), kBankBytes));
	data.push_back(0xf7);
	return Write(path, data);
}

bool
WriteVoice(const std::string& path, const Voice& voice)
{
	std::vector<uint8_t> data = { 0xf0, 0x43, 0, 0, 1, 0x1b };
	data.insert(data.end(), voice.bytes.begin(), voice.bytes.end());
	data.resize(data.size() + kNameLength);
	NameTo(voice.name, &data[data.size() - kNameLength]);
	data.push_back(Checksum(&data[6], data.size() - 6));
	data.push_back(0xf7);
	return Write(path, data);
}
