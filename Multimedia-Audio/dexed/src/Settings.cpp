#include "Settings.h"

#include "Voice.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <strings.h>

static std::vector<Setting>
MakeSettings()
{
	std::vector<Setting> all(kSettingCount);
	auto number = [&](int id, const std::string& name, double most, double normal,
			double least = 0) {
		all[id] = { name, least, most, normal, false, {} };
	};
	auto choice = [&](int id, const std::string& name, int normal,
			std::vector<std::string> choices) {
		all[id] = { name, 0, choices.size() - 1.0, (double)normal, false, choices };
	};
	auto toggle = [&](int id, const std::string& name, bool on = false) {
		choice(id, name, on, { "Off", "On" });
	};
	auto smooth = [&](int id, const std::string& name, double least, double normal) {
		all[id] = { name, least, 1, normal, true, {} };
	};

	const std::vector<std::string> curves = { "-Lin", "-Exp", "+Exp", "+Lin" };
	for (int op = 1; op <= kOperators; op++) {
		const std::string name = "OP" + std::to_string(op) + " ";
		for (int i = 0; i < 4; i++) {
			number(Of(op, kRate1 + i), name + "rate " + std::to_string(i + 1), 99, 99);
			number(Of(op, kLevel1 + i), name + "level " + std::to_string(i + 1), 99, 99);
		}
		number(Of(op, kBreakPoint), name + "break point", 99, 39);
		number(Of(op, kLeftDepth), name + "left depth", 99, 0);
		number(Of(op, kRightDepth), name + "right depth", 99, 0);
		choice(Of(op, kLeftCurve), name + "left curve", 0, curves);
		choice(Of(op, kRightCurve), name + "right curve", 0, curves);
		number(Of(op, kRateScaling), name + "rate scaling", 7, 0);
		number(Of(op, kAmpSens), name + "amp mod sensitivity", 3, 0);
		number(Of(op, kVelocity), name + "velocity sensitivity", 7, 0);
		number(Of(op, kOutLevel), name + "output level", 99, 0);
		choice(Of(op, kFixed), name + "frequency mode", 0, { "Ratio", "Fixed" });
		number(Of(op, kCoarse), name + "coarse", 31, 1);
		number(Of(op, kFine), name + "fine", 99, 0);
		number(Of(op, kDetune), name + "detune", 14, 7);
		toggle(kOperatorOn + op - 1, name + "on", true);
	}
	for (int i = 0; i < 4; i++) {
		number(kPitchRate1 + i, "Pitch rate " + std::to_string(i + 1), 99, 99);
		number(kPitchLevel1 + i, "Pitch level " + std::to_string(i + 1), 99, 50);
	}
	number(kAlgorithm, "Algorithm", 31, 0);
	number(kFeedback, "Feedback", 7, 0);
	toggle(kKeySync, "Oscillator key sync");
	number(kLfoSpeed, "LFO speed", 99, 35);
	number(kLfoDelay, "LFO delay", 99, 0);
	number(kLfoPitch, "LFO pitch depth", 99, 0);
	number(kLfoAmp, "LFO amp depth", 99, 0);
	toggle(kLfoSync, "LFO key sync");
	choice(kLfoWave, "LFO wave", 0,
		{ "Triangle", "Saw down", "Saw up", "Square", "Sine", "S & hold" });
	number(kPitchSens, "Pitch mod sensitivity", 7, 0);
	number(kTranspose, "Transpose", 48, 24);
	// An operator keeps what INIT VOICE has.
	const Bytes init = InitVoice();
	for (int id = 0; id < kVoiceBytes; id++)
		all[id].normal = init[id];

	smooth(kOutput, "Output", 0, 1);
	smooth(kCutoff, "Cutoff", 0, 1);
	smooth(kResonance, "Resonance", 0, 0);
	smooth(kTune, "Tune", -1, 0);
	toggle(kMono, "Mono");
	number(kPortamento, "Portamento", 99, 0);
	toggle(kGlissando, "Glissando");
	choice(kEngine, "Engine", kMarkOne, { "Modern", "Mark I", "OPL" });
	number(kBendUp, "Pitch bend up", 48, 3);
	number(kBendDown, "Pitch bend down", 48, 3);
	number(kBendStep, "Pitch bend step", 12, 0);
	static const char* const kFrom[] = { "Wheel", "Foot", "Breath", "Aftertouch" };
	for (int i = 0; i < 4; i++) {
		const int id = kWheelRange + i * 4;
		const std::string name = kFrom[i];
		number(id, name + " range", 99, 0);
		toggle(id + 1, name + " to pitch");
		toggle(id + 2, name + " to amp");
		toggle(id + 3, name + " to EG bias");
	}
	toggle(kOctaves, "Transpose by the scale", true);
	toggle(kSoftVelocity, "DX7 velocity");
	toggle(kMpe, "MPE");
	number(kMpeRange, "MPE bend range", 48, 24);
	return all;
}

const Setting&
About(int id)
{
	static const std::vector<Setting> sAll = MakeSettings();
	return sAll.at(id);
}

double
Normalized(int id, double plain)
{
	const Setting& about = About(id);
	return (std::clamp(plain, about.least, about.most) - about.least)
		/ (about.most - about.least);
}

double
Plain(int id, double normalized)
{
	const Setting& about = About(id);
	const double plain = about.least
		+ std::clamp(normalized, 0.0, 1.0) * (about.most - about.least);
	return about.smooth ? plain : std::round(plain);
}

std::string
NoteName(int key)
{
	static const char* const kNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G",
		"G#", "A", "A#", "B" };
	// Middle C, 60, is C3 on a DX7.
	return kNames[(key + 12) % 12] + std::to_string((key + 12) / 12 - 3);
}

std::string
ValueText(int id, double plain)
{
	const Setting& about = About(id);
	const int whole = (int)std::lround(plain);
	if (!about.choices.empty())
		return about.choices[std::clamp(whole, 0, (int)about.choices.size() - 1)];
	char text[32];
	if (id == kTune)
		snprintf(text, sizeof(text), "%+.1f cents", plain * 100);
	else if (id == kCutoff && plain >= 1)
		return "Open";
	else if (about.smooth)
		snprintf(text, sizeof(text), "%.0f %%", plain * 100);
	else if (id == kAlgorithm)
		return std::to_string(whole + 1);
	else if (id == kTranspose)
		return NoteName(whole + 36);
	else if (InOperator(id) && id % kPerOperator == kBreakPoint)
		return NoteName(whole + 21);
	else if (InOperator(id) && id % kPerOperator == kDetune)
		snprintf(text, sizeof(text), whole == 7 ? "0" : "%+d", whole - 7);
	else
		return std::to_string(whole);
	return text;
}

bool
ReadValue(int id, const char* text, double& plain)
{
	const Setting& about = About(id);
	while (*text == ' ')
		text++;
	for (size_t i = 0; i < about.choices.size(); i++)
		if (strcasecmp(text, about.choices[i].c_str()) == 0) {
			plain = i;
			return true;
		}
	const bool note = id == kTranspose
		|| (InOperator(id) && id % kPerOperator == kBreakPoint);
	if (note)
		for (int i = 0; i <= about.most; i++)
			if (strcasecmp(text, ValueText(id, i).c_str()) == 0) {
				plain = i;
				return true;
			}
	if (strcasecmp(text, "open") == 0 && id == kCutoff) {
		plain = 1;
		return true;
	}
	char* end;
	const double value = strtod(text, &end);
	if (end == text || !std::isfinite(value) || note)
		return false;
	if (about.smooth)
		plain = value / 100;
	else if (id == kAlgorithm)
		plain = value - 1;
	else if (InOperator(id) && id % kPerOperator == kDetune)
		plain = value + 7;
	else
		plain = value;
	return true;
}
