#include "State.h"

#include <algorithm>

using namespace Steinberg;

static const int32 kStateVersion = 1;
// A scale of Scala is a few kB.
static const int32 kLongestText = 1024 * 1024;

static bool
ReadText(IBStreamer& stream, std::string& text)
{
	int32 length = 0;
	if (!stream.readInt32(length) || length < 0 || length > kLongestText)
		return false;
	text.assign(length, '\0');
	return length == 0 || stream.readRaw(&text[0], length) == length;
}

static bool
WriteText(IBStreamer& stream, const std::string& text)
{
	const int32 length = (int32)std::min(text.size(), (size_t)kLongestText);
	return stream.writeInt32(length)
		&& (length == 0 || stream.writeRaw(text.data(), length) == length);
}

bool
ReadState(IBStream* state, std::vector<double>& values, Extra& extra)
{
	if (state == nullptr)
		return false;
	IBStreamer stream(state, kLittleEndian);
	int32 version = 0;
	int32 count = 0;
	if (!stream.readInt32(version) || version != kStateVersion
		|| !stream.readInt32(count) || count < 1 || count > kSettingCount)
		return false;
	std::vector<double> read(kSettingCount);
	for (int i = 0; i < kSettingCount; i++) {
		read[i] = Normalized(i, About(i).normal);
		if (i < count
			&& (!stream.readDouble(read[i]) || !(read[i] >= 0 && read[i] <= 1)))
			return false;
	}
	Extra more;
	int32 number = 0;
	if (!ReadText(stream, more.name) || !ReadText(stream, more.bank.name)
		|| !stream.readInt32(number)
		|| stream.readRaw(more.bank.packed.data(), kBankBytes) != kBankBytes
		|| !ReadText(stream, more.scaleName) || !ReadText(stream, more.scale)
		|| !ReadText(stream, more.keysName) || !ReadText(stream, more.keys))
		return false;
	more.number = std::clamp(number, -1, kBankVoices - 1);
	values = read;
	extra = more;
	return true;
}

bool
WriteState(IBStream* state, const std::vector<double>& values, const Extra& extra)
{
	if (state == nullptr)
		return false;
	IBStreamer stream(state, kLittleEndian);
	bool good = stream.writeInt32(kStateVersion) && stream.writeInt32(kSettingCount);
	for (int i = 0; i < kSettingCount && good; i++)
		good = stream.writeDouble(values[i]);
	return good && WriteText(stream, extra.name) && WriteText(stream, extra.bank.name)
		&& stream.writeInt32(extra.number)
		&& stream.writeRaw(extra.bank.packed.data(), kBankBytes) == kBankBytes
		&& WriteText(stream, extra.scaleName) && WriteText(stream, extra.scale)
		&& WriteText(stream, extra.keysName) && WriteText(stream, extra.keys);
}
