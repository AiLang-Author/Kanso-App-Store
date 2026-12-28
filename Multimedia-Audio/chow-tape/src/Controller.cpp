// The half of CHOW Tape that a host shows: the settings, presets and mix groups.

#include "Controller.h"

#include "State.h"
#include "TapeView.h"

#include "base/source/fstring.h"
#include "pluginterfaces/base/ustring.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <vector>

using namespace Steinberg;
using namespace Steinberg::Vst;

static std::mutex sShowLock;
static std::map<int64_t, std::weak_ptr<Show>> sShows;

int64_t
Publish(const std::shared_ptr<Show>& show)
{
	static int64_t sNext = 1;
	std::lock_guard<std::mutex> lock(sShowLock);
	for (auto it = sShows.begin(); it != sShows.end();)
		it = it->second.expired() ? sShows.erase(it) : std::next(it);
	sShows[sNext] = show;
	return sNext++;
}

std::shared_ptr<Show>
Published(int64_t number)
{
	std::lock_guard<std::mutex> lock(sShowLock);
	auto it = sShows.find(number);
	return it == sShows.end() ? nullptr : it->second.lock();
}

// All of them in this host, for the mix groups. Each window has a thread of its own,
// and one that turns something may get here again.
static std::recursive_mutex sGroupLock;
static std::vector<TapeController*> sControllers;

void
ValueText(int id, double normalized, char* text, size_t size)
{
	const Setting& setting = kSettings[id];
	double value = Plain(id, normalized);
	if (setting.choices > 0) {
		snprintf(text, size, "%s", ChoiceName(id, (int)value));
		return;
	}
	const char* unit = setting.unit;
	int digits = setting.digits;
	if (std::strcmp(unit, "%") == 0)
		value *= 100;
	else if (std::strcmp(unit, "Hz") == 0 && value >= 1000) {
		value /= 1000;
		unit = "kHz";
		digits = 2;
	}
	// No "-0".
	if (std::fabs(value) < 0.5 * std::pow(10.0, -digits))
		value = 0;
	const bool close = unit[0] == '\0' || unit[0] == '%' || id == kAzimuth;
	snprintf(text, size, "%.*f%s%s", digits, value, close ? "" : " ", unit);
}

// A knob that a host shows and reads in the units of the setting.
class Knob : public Parameter {
public:
	Knob(const TChar* name, const TChar* unit, int id)
		: Parameter(name, id, unit, Normalized(id, kSettings[id].normal))
	{
	}

	void toString(ParamValue normalized, String128 string) const SMTG_OVERRIDE
	{
		char text[64];
		ValueText((int)getInfo().id, normalized, text, sizeof(text));
		String wide;
		wide.fromUTF8(text);
		wide.copyTo16(string, 0, 127);
	}

	bool fromString(const TChar* string, ParamValue& normalized) const SMTG_OVERRIDE
	{
		char text[128];
		UString(const_cast<TChar*>(string), 128).toAscii(text, sizeof(text));
		char* end;
		double value = strtod(text, &end);
		if (end == text)
			return false;
		const int id = (int)getInfo().id;
		if (strpbrk(end, "kK") != NULL)
			value *= 1000;
		if (std::strcmp(kSettings[id].unit, "%") == 0)
			value /= 100;
		normalized = Normalized(id, value);
		return true;
	}

	ParamValue toPlain(ParamValue normalized) const SMTG_OVERRIDE
	{
		return Plain((int)getInfo().id, normalized);
	}

	ParamValue toNormalized(ParamValue plain) const SMTG_OVERRIDE
	{
		return Normalized((int)getInfo().id, plain);
	}
};

FUnknown*
TapeController::Create(void*)
{
	return static_cast<IEditController*>(new TapeController);
}

tresult PLUGIN_API
TapeController::initialize(FUnknown* context)
{
	tresult result = EditController::initialize(context);
	if (result != kResultOk)
		return result;
	for (int i = 0; i < kSettingCount; i++) {
		const Setting& setting = kSettings[i];
		String128 name;
		String128 unit;
		UString(name, 128).fromAscii(setting.name);
		// The value has the unit with it.
		UString(unit, 128).fromAscii("");
		if (setting.choices == 0) {
			parameters.addParameter(new Knob(name, unit, i));
			continue;
		}
		StringListParameter* list = new StringListParameter(name, i);
		for (int k = 0; k < setting.choices; k++) {
			String128 choice;
			UString(choice, 128).fromAscii(ChoiceName(i, k));
			list->appendString(choice);
		}
		const ParamValue normal = Normalized(i, setting.normal);
		list->getInfo().defaultNormalizedValue = normal;
		list->setNormalized(normal);
		parameters.addParameter(list);
	}
	std::lock_guard<std::recursive_mutex> lock(sGroupLock);
	sControllers.push_back(this);
	return kResultOk;
}

tresult PLUGIN_API
TapeController::terminate()
{
	{
		std::lock_guard<std::recursive_mutex> lock(sGroupLock);
		sControllers.erase(std::remove(sControllers.begin(), sControllers.end(),
			this), sControllers.end());
	}
	return EditController::terminate();
}

tresult PLUGIN_API
TapeController::notify(IMessage* message)
{
	int64 number = 0;
	if (message == nullptr || std::strcmp(message->getMessageID(), kShowMessage) != 0
		|| message->getAttributes()->getInt(kShowNumber, number) != kResultOk)
		return EditController::notify(message);
	std::atomic_store(&fShow, Published(number));
	return kResultOk;
}

tresult PLUGIN_API
TapeController::setComponentState(IBStream* state)
{
	ParamValue values[kSettingCount];
	if (!ReadState(state, values))
		return kResultFalse;
	for (int i = 0; i < kSettingCount; i++)
		setParamNormalized(i, values[i]);
	fPreset = -1;
	for (int i = 0; i < kPresetCount && fPreset < 0; i++)
		if (IsPreset(i))
			fPreset = i;
	return kResultOk;
}

// Only the preset the settings started from, for the window.
tresult PLUGIN_API
TapeController::setState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	int32 preset = 0;
	if (!stream.readInt32(preset) || preset < -1 || preset >= kPresetCount)
		return kResultFalse;
	fPreset = preset;
	return kResultOk;
}

tresult PLUGIN_API
TapeController::getState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	return stream.writeInt32(fPreset) ? kResultOk : kResultFalse;
}

IPlugView* PLUGIN_API
TapeController::createView(FIDString name)
{
	if (name != nullptr && std::strcmp(name, ViewType::kEditor) == 0)
		return new TapeView(this);
	return nullptr;
}

template <typename Call>
void
TapeController::InGroup(Call call)
{
	std::lock_guard<std::recursive_mutex> lock(sGroupLock);
	const double group = getParamNormalized(kMixGroup);
	for (TapeController* other : sControllers)
		if (other == this
			|| (group > 0 && other->getParamNormalized(kMixGroup) == group))
			call(other);
}

void
TapeController::Begin(int id)
{
	if (id == kMixGroup)
		beginEdit(id);
	else
		InGroup([id](TapeController* it) { it->beginEdit(id); });
}

void
TapeController::Turn(int id, double value)
{
	if (id == kMixGroup) {
		setParamNormalized(id, value);
		performEdit(id, value);
		JoinGroup();
		return;
	}
	InGroup([id, value](TapeController* it) {
		it->setParamNormalized(id, value);
		it->performEdit(id, value);
	});
}

void
TapeController::End(int id)
{
	if (id == kMixGroup)
		endEdit(id);
	else
		InGroup([id](TapeController* it) { it->endEdit(id); });
}

// Takes the settings of those that are in the group already.
void
TapeController::JoinGroup()
{
	std::lock_guard<std::recursive_mutex> lock(sGroupLock);
	const double group = getParamNormalized(kMixGroup);
	if (group == 0)
		return;
	for (TapeController* other : sControllers) {
		if (other == this || other->getParamNormalized(kMixGroup) != group)
			continue;
		for (int i = 0; i < kMixGroup; i++) {
			const double value = other->getParamNormalized(i);
			if (value == getParamNormalized(i))
				continue;
			beginEdit(i);
			setParamNormalized(i, value);
			performEdit(i, value);
			endEdit(i);
		}
		fPreset = other->fPreset;
		return;
	}
}

bool
TapeController::IsPreset(int preset)
{
	if (preset < 0)
		return false;
	for (int i = 0; i < kSettingCount; i++)
		if (!KeptByPresets(i) && std::fabs(getParamNormalized(i)
				- Normalized(i, kPresets[preset].values[i])) > 1e-5)
			return false;
	return true;
}

void
TapeController::TakePreset(int preset)
{
	startGroupEdit();
	for (int i = 0; i < kSettingCount; i++) {
		if (KeptByPresets(i))
			continue;
		Begin(i);
		Turn(i, Normalized(i, kPresets[preset].values[i]));
		End(i);
	}
	finishGroupEdit();
	InGroup([preset](TapeController* it) { it->fPreset = preset; });
}

// The sound has another delay when the oversampling is another. The window looks
// now and then, as the sound knows of a new setting only after a moment.
void
TapeController::CheckLatency()
{
	const std::shared_ptr<Show> show = Shown();
	const int latency = show ? show->latency.load() : -1;
	if (latency < 0 || latency == fLatency)
		return;
	if (fLatency >= 0 && getComponentHandler() != nullptr)
		getComponentHandler()->restartComponent(kLatencyChanged);
	fLatency = latency;
}
