// Upstream's list of settings as a table.

#include "Settings.h"

// Upstream's list wants this first.
#include <juce_audio_processors/juce_audio_processors.h>

#include "zlp/zlp_definitions.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

struct Row {
	Setting								about;
	juce::NormalisableRange<float>		range;
};

static_assert(zlp::kBandNum == kBandCount);

static const char*
UnitOf(int id)
{
	if (id < kGlobalCount) {
		switch (id) {
			case kOutGain: return "dB";
			case kGainScale: return "%";
			case kLookahead: return "ms";
		}
		return "";
	}
	switch (InBand(id)) {
		case kFreq:
		case kSideFreq:
			return "Hz";
		case kGain:
		case kTargetGain:
		case kThreshold:
		case kKnee:
			return "dB";
		case kAttack:
		case kRelease:
		case kRmsLength:
			return "ms";
		case kRmsMix:
		case kSmooth:
			return "%";
	}
	return "";
}

static std::vector<Row>
MakeRows()
{
	std::vector<Row> rows;
	const auto layout = zlp::getParameterLayout();
	for (const auto& setting : layout.all) {
		const int id = (int)rows.size();
		Row row;
		row.range = setting->range;
		row.about = { setting->id, setting->name, UnitOf(id), 1, setting->choices,
			setting->range.start, setting->range.end, setting->normal };
		if (id >= kGlobalCount) {
			// "Freq0" is "Band 1 Freq" in a host.
			const std::string number = std::to_string(BandOf(id));
			std::string& name = row.about.name;
			name.resize(name.size() - number.size());
			name = "Band " + std::to_string(BandOf(id) + 1) + " " + name;
			if (InBand(id) == kQ || InBand(id) == kSideQ || InBand(id) == kGain
				|| InBand(id) == kTargetGain)
				row.about.digits = 2;
		}
		rows.push_back(std::move(row));
	}
	return rows;
}

static const Row&
RowOf(int id)
{
	static const std::vector<Row> sRows = MakeRows();
	return sRows.at(id);
}

const Setting&
About(int id)
{
	return RowOf(id).about;
}

double
Normalized(int id, double plain)
{
	const auto& range = RowOf(id).range;
	const float value = std::clamp((float)plain, range.start, range.end);
	return std::clamp((double)range.convertTo0to1(value), 0.0, 1.0);
}

double
Plain(int id, double normalized)
{
	const auto& range = RowOf(id).range;
	return range.snapToLegalValue(
		range.convertFrom0to1((float)std::clamp(normalized, 0.0, 1.0)));
}

std::string
ValueText(int id, double plain)
{
	const Setting& about = About(id);
	if (!about.choices.empty())
		return about.choices[std::clamp((int)std::lround(plain), 0,
			(int)about.choices.size() - 1)];
	const char* unit = about.unit;
	int digits = about.digits;
	if (unit[0] == 'H') {
		if (plain >= 1000) {
			plain /= 1000;
			unit = "kHz";
			digits = 2;
		} else if (plain >= 100)
			digits = 0;
	}
	// No "-0".
	if (std::fabs(plain) < 0.5 * std::pow(10.0, -digits))
		plain = 0;
	char text[64];
	snprintf(text, sizeof(text), "%.*f%s%s", digits, plain,
		unit[0] == '\0' || unit[0] == '%' ? "" : " ", unit);
	return text;
}

bool
HasGain(int type)
{
	return type == kPeak || type == kLowShelf || type == kHighShelf
		|| type == kTiltShelf || type == kFlatTilt || type == kFlatGain;
}

bool
HasQ(int type)
{
	return type != kFlatTilt && type != kFlatGain;
}
